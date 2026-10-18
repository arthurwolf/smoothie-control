#include "sc_platform/transport.hpp"
#include "sdkconfig.h"
#include <cstring>
#include <esp_crt_bundle.h>
#include <freertos/FreeRTOS.h>
namespace smoothie_control::platform {
namespace {
ScError error(const Status &s) {
    return sc_error(s.code, s.message);
}
OperationId operation_id(RequestKey key) {
    return {key.session_id, key.request_id};
}
struct ResponseHeaders {
    std::map<std::string, std::string> values;
    size_t bytes = 0;
    Status status;
    static esp_err_t receive(esp_http_client_event_t *event) try {
        auto *headers = static_cast<ResponseHeaders *>(event->user_data);
        if (!headers || event->event_id != HTTP_EVENT_ON_HEADER)
            return ESP_OK;
        if (!event->header_key || !event->header_value) {
            headers->status = {"http_header_invalid", "Missing response header bytes"};
            return ESP_FAIL;
        }
        const size_t key_size = strnlen(event->header_key, 129), value_size = strnlen(event->header_value, 2049);
        if (key_size == 0 || key_size > 128 || value_size > 2048 || headers->values.size() >= 32 ||
            headers->bytes + key_size + value_size > 8192) {
            headers->status = {"resource_limit", "HTTP response headers"};
            return ESP_FAIL;
        }
        std::string name(event->header_key, key_size), value(event->header_value, value_size);
        for (char &byte : name) {
            if (byte >= 'A' && byte <= 'Z')
                byte += 32;
        }
        if (name.find_first_of("\r\n:") != std::string::npos || value.find_first_of("\r\n") != std::string::npos) {
            headers->status = {"http_header_invalid", "Response header control bytes"};
            return ESP_FAIL;
        }
        headers->bytes += key_size + value_size;
        auto found = headers->values.find(name);
        if (found == headers->values.end())
            headers->values.emplace(std::move(name), std::move(value));
        else
            found->second += ", " + value;
        return ESP_OK;
    } catch (const std::bad_alloc &) {
        AllocationBoundary::failed();
        return ESP_ERR_NO_MEM;
    } catch (const std::length_error &) {
        AllocationBoundary::failed();
        return ESP_ERR_NO_MEM;
    }
};

} // namespace
void Transport::emit(MachineEvent event) {
    event.now_ms = now_ms();
    if (!sink_(std::move(event)))
        overflow_.store(true);
}
bool Transport::schedule(RequestKey key, std::function<void(const std::shared_ptr<Operation> &)> work) {
    auto op =
        std::make_shared<Operation>(operation_id(key), now_ms() + limits_.write_timeout_ms + limits_.read_timeout_ms);
    if (executor_.submit(
            op, [op, work = std::move(work)] { work(op); },
            [this, key, op] {
                if (op->finish_once())
                    emit({0, TransportError{key, sc_error("resource_limit", "allocation"),
                                            DeliveryState::outcome_unknown}});
            }))
        return true;
    emit({0,
          TransportError{key, sc_error("resource_limit", "Transport operation queue full"), DeliveryState::not_sent}});
    return false;
}
void Transport::open(const OpenTransport &request) {
    schedule(request.key, [this, request](const auto &op) {
        if (op->cancelled() || op->expired()) {
            emit({0, TransportError{request.key, sc_error("cancelled", "Transport open cancelled"),
                                    DeliveryState::not_sent}});
            return;
        }
#if !CONFIG_SC_MACHINE_ENABLED
        emit({0, TransportError{request.key,
                                sc_error("permission_denied", "Machine transports disabled by firmware configuration"),
                                DeliveryState::not_sent}});
        return;
#endif
        std::unique_lock<std::mutex> lock(mutex_);
        if (connected_.load() || uart_owned_ || websocket_) {
            emit({0, TransportError{request.key, sc_error("transport_busy", "Explicit close required before reconnect"),
                                    DeliveryState::not_sent}});
            return;
        }
        config_ = request.config;
        connection_key_ = request.key;
        closing_.store(false);
        terminal_reported_.store(false);
        opened_reported_.store(false);
        websocket_fragmented_ = false;
        websocket_frame_active_ = false;
        Status s;
        if (config_.kind == TransportConfig::Kind::serial) {
            const auto &p = board_.profile();
            if (!serial_confirmed_ || p.uart_tx < 0 || p.uart_rx < 0 || config_.baud_rate < 1200 ||
                config_.baud_rate > 2000000 || config_.port_id.value_or("") != "uart1")
                s = Status::failure("serial_config_invalid",
                                    "Explicit uart1 and profile pins/baud required; connector voltage not qualified");
            if (s.ok()) {
                uart_config_t c{};
                c.baud_rate = config_.baud_rate;
                c.data_bits = UART_DATA_8_BITS;
                c.parity = UART_PARITY_DISABLE;
                c.stop_bits = UART_STOP_BITS_1;
                c.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
                c.source_clk = UART_SCLK_DEFAULT;
                s = idf_status(uart_param_config(uart_, &c), "UART parameters");
                if (s.ok()) {
                    uart_pins_owned_ = 3;
                    s = idf_status(uart_set_pin(uart_, p.uart_tx, p.uart_rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE),
                                   "UART pins");
                }
                if (s.ok()) {
                    s = idf_status(uart_driver_install(uart_, 8192, 0, 32, &uart_events_, 0), "UART driver");
                    uart_owned_ = s.ok();
                    if (!s.ok())
                        uart_events_ = nullptr;
                }
            }
            if (s.ok()) {
                connected_.store(true);
                emit({0, TransportOpened{request.key}});
            }
        } else {
            if (!network_.connected())
                s = Status::failure("network_unavailable", "Wi-Fi station has no address");
            if (s.ok())
                s = validate_endpoint(config_.kind == TransportConfig::Kind::websocket ? config_.url : config_.base_url,
                                      config_.kind == TransportConfig::Kind::websocket);
            if (s.ok() && config_.kind == TransportConfig::Kind::http) {
                connected_.store(true);
                emit({0, TransportOpened{request.key}});
            }
            if (s.ok() && config_.kind == TransportConfig::Kind::websocket) {
                esp_websocket_client_config_t c{};
                c.uri = config_.url.c_str();
                c.disable_auto_reconnect = true;
                c.enable_close_reconnect = false;
                c.network_timeout_ms = limits_.connect_timeout_ms;
                c.buffer_size = 4096;
                c.task_stack = 6144;
                c.crt_bundle_attach = esp_crt_bundle_attach;
                websocket_ = esp_websocket_client_init(&c);
                if (!websocket_)
                    s = Status::failure("resource_limit", "WebSocket client allocation");
                if (s.ok())
                    s = idf_status(esp_websocket_register_events(websocket_, WEBSOCKET_EVENT_ANY,
                                                                 &Transport::websocket_event, this),
                                   "WebSocket callbacks");
                if (s.ok())
                    s = idf_status(esp_websocket_client_start(websocket_), "WebSocket start");
            }
        }
        if (!s.ok()) {
            lock.unlock();
            auto cleanup = close_now();
            if (!cleanup.ok())
                s = Status::failure(cleanup.code,
                                    "Transport startup cleanup failed; driver remains owned until explicit close");
            terminal_reported_.store(true);
            emit({0, TransportError{request.key, error(s), DeliveryState::not_sent}});
        }
    });
}
void Transport::write(const WriteBytes &request) {
    if (request.bytes.size() > limits_.max_write_bytes) {
        emit({0,
              TransportError{request.key, sc_error("resource_limit", "Serial write bound"), DeliveryState::not_sent}});
        return;
    }
    schedule(request.key, [this, request](const auto &op) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!uart_owned_ || !connected_.load() || request.key.session_id != connection_key_.session_id ||
            op->cancelled() || op->expired()) {
            emit({0, TransportError{request.key,
                                    sc_error("transport_unavailable", "UART session unavailable or cancelled"),
                                    DeliveryState::not_sent}});
            return;
        }
        size_t sent = 0;
        while (sent < request.bytes.size() && !op->cancelled() && !op->expired()) {
            const auto n = uart_tx_chars(uart_, reinterpret_cast<const char *>(request.bytes.data() + sent),
                                         std::min<size_t>(128, request.bytes.size() - sent));
            if (n < 0)
                break;
            if (!n) {
                vTaskDelay(1);
                continue;
            }
            sent += n;
        }
        const auto state = sent == 0                      ? DeliveryState::not_sent
                           : sent == request.bytes.size() ? DeliveryState::sent_unacknowledged
                                                          : DeliveryState::partially_sent;
        // UART FIFO acceptance is not an acknowledgement from the machine.
        emit({0, TransportWriteCompleted{request.key, sent, state}});
    });
}
void Transport::websocket_send(const WebsocketSend &request) {
    if (request.bytes.size() > limits_.max_write_bytes) {
        emit({0, TransportError{request.key, sc_error("resource_limit", "WebSocket message bound"),
                                DeliveryState::not_sent}});
        return;
    }
    schedule(request.key, [this, request](const auto &op) {
        if (op->cancelled() || op->expired() || !connected_.load() || !websocket_ ||
            request.key.session_id != connection_key_.session_id) {
            emit({0, TransportError{request.key, sc_error("transport_unavailable", "WebSocket unavailable/cancelled"),
                                    DeliveryState::not_sent}});
            return;
        }
        // Machine service supplies complete protocol text; never split commands.
        int count = esp_websocket_client_send_text(websocket_, reinterpret_cast<const char *>(request.bytes.data()),
                                                   request.bytes.size(), pdMS_TO_TICKS(limits_.write_timeout_ms));
        auto delivery = count < 0                               ? DeliveryState::outcome_unknown
                        : size_t(count) == request.bytes.size() ? DeliveryState::sent_unacknowledged
                                                                : DeliveryState::partially_sent;
        if (count >= 0)
            emit({0, TransportWriteCompleted{request.key, size_t(count), delivery}});
        if (count < 0)
            emit({0, TransportError{request.key, sc_error("transport_write_failed", "WebSocket send incomplete"),
                                    delivery}});
    });
}
void Transport::http(const HttpRequest &request) {
    if (request.body.size() > limits_.max_write_bytes || request.path.empty() || request.path[0] != '/' ||
        request.path.rfind("//", 0) == 0 || request.path.find_first_of("\r\n") != std::string::npos) {
        emit({0, TransportError{request.key, sc_error("http_request_invalid", "Request body/path bound"),
                                DeliveryState::not_sent}});
        return;
    }
    schedule(request.key, [this, request](const auto &op) {
        if (op->cancelled() || op->expired() || !connected_.load() || config_.kind != TransportConfig::Kind::http ||
            request.key.session_id != connection_key_.session_id) {
            emit(
                {0, TransportError{request.key, sc_error("transport_unavailable", "HTTP session unavailable/cancelled"),
                                   DeliveryState::not_sent}});
            return;
        }
        std::string url = config_.base_url;
        if (!url.empty() && url.back() == '/')
            url.pop_back();
        url += request.path;
        auto valid = validate_endpoint(url);
        if (!valid.ok()) {
            emit({0, TransportError{request.key, error(valid), DeliveryState::not_sent}});
            return;
        }
        ResponseHeaders headers;
        esp_http_client_config_t config{};
        config.url = url.c_str();
        config.event_handler = &ResponseHeaders::receive;
        config.user_data = &headers;
        config.timeout_ms = limits_.read_timeout_ms;
        config.disable_auto_redirect = true;
        config.crt_bundle_attach = esp_crt_bundle_attach;
        config.buffer_size = 4096;
        HttpClientOwner client{esp_http_client_init(&config)};
        if (!client) {
            emit({0, TransportError{request.key, sc_error("resource_limit", "HTTP client"), DeliveryState::not_sent}});
            return;
        }
        esp_http_client_method_t method = HTTP_METHOD_GET;
        if (request.method == "POST")
            method = HTTP_METHOD_POST;
        else if (request.method == "PUT")
            method = HTTP_METHOD_PUT;
        else if (request.method == "DELETE")
            method = HTTP_METHOD_DELETE;
        else if (request.method != "GET") {
            client.close();
            emit({0, TransportError{request.key, sc_error("http_method_unsupported", request.method),
                                    DeliveryState::not_sent}});
            return;
        }
        Status s = idf_status(esp_http_client_set_method(client, method), "HTTP method");
        size_t header_bytes = 0;
        if (request.headers.size() > 32)
            s = Status::failure("resource_limit", "HTTP header count");
        for (const auto &h : request.headers) {
            if (!s.ok())
                break;
            header_bytes += h.first.size() + h.second.size();
            if (header_bytes > 8192 || h.first.empty() || h.first.size() > 128 || h.second.size() > 4096 ||
                h.first.find('\0') != std::string::npos || h.second.find('\0') != std::string::npos ||
                h.first.find_first_of("\r\n:") != std::string::npos ||
                h.second.find_first_of("\r\n") != std::string::npos) {
                s = Status::failure("http_header_invalid", "Header injection/bound");
                break;
            }
            s = idf_status(esp_http_client_set_header(client, h.first.c_str(), h.second.c_str()), "HTTP header");
        }
        size_t sent = 0;
        bool opened = false;
        if (s.ok()) {
            s = idf_status(esp_http_client_open(client, request.body.size()), "HTTP open");
            opened = s.ok();
        }
        while (s.ok() && sent < request.body.size()) {
            if (op->cancelled() || op->expired()) {
                s = Status::failure("cancelled", "HTTP upload cancelled/deadline");
                break;
            }
            int n = esp_http_client_write(client, reinterpret_cast<const char *>(request.body.data() + sent),
                                          std::min<size_t>(4096, request.body.size() - sent));
            if (n <= 0) {
                s = Status::failure("http_write_failed", "HTTP upload failed");
                break;
            }
            sent += n;
        }
        TransportResponse response;
        response.delivery_state = !opened                      ? DeliveryState::not_sent
                                  : sent < request.body.size() ? DeliveryState::partially_sent
                                                               : DeliveryState::sent_unacknowledged;
        if (s.ok()) {
            auto length = esp_http_client_fetch_headers(client);
            if (length < 0 || uint64_t(length) > limits_.max_receive_bytes)
                s = Status::failure("resource_limit", "HTTP response length");
            if (!headers.status.ok())
                s = headers.status;
            response.status = esp_http_client_get_status_code(client);
            response.headers = std::move(headers.values);
            std::array<uint8_t, 4096> buffer;
            while (s.ok()) {
                if (op->cancelled() || op->expired()) {
                    s = Status::failure("cancelled", "HTTP response cancelled/deadline");
                    break;
                }
                int n = esp_http_client_read(client, reinterpret_cast<char *>(buffer.data()), buffer.size());
                if (n < 0) {
                    s = Status::failure("http_read_failed", "HTTP body read");
                    break;
                }
                if (!n) {
                    if (!esp_http_client_is_complete_data_received(client))
                        s = Status::failure("http_body_truncated", "Incomplete HTTP response");
                    break;
                }
                if (response.body.size() + n > limits_.max_receive_bytes) {
                    s = Status::failure("resource_limit", "HTTP aggregate response");
                    break;
                }
                response.body.insert(response.body.end(), buffer.begin(), buffer.begin() + n);
            }
        }
        esp_http_client_close(client);
        client.close();
        if (s.ok())
            emit({0, TransportResponseEvent{request.key, std::move(response)}});
        else
            emit({0, TransportError{request.key, error(s),
                                    opened ? DeliveryState::outcome_unknown : DeliveryState::not_sent}});
    });
}
void Transport::websocket_event(void *p, esp_event_base_t, int32_t event, void *data) try {
    auto *self = static_cast<Transport *>(p);
    auto *received = static_cast<esp_websocket_event_data_t *>(data);
    if (self->closing_.load())
        return;
    if (event == WEBSOCKET_EVENT_CONNECTED) {
        if (self->terminal_reported_.load())
            return;
        self->connected_.store(true);
        if (!self->opened_reported_.exchange(true))
            self->emit({0, TransportOpened{self->connection_key_}});
        return;
    }
    if (event == WEBSOCKET_EVENT_DISCONNECTED || event == WEBSOCKET_EVENT_CLOSED) {
        self->connected_.store(false);
        if (!self->terminal_reported_.exchange(true))
            self->emit({0, TransportClosed{self->connection_key_}});
        return;
    }
    if (event == WEBSOCKET_EVENT_ERROR) {
        self->connected_.store(false);
        if (!self->terminal_reported_.exchange(true))
            self->emit(
                {0, TransportError{self->connection_key_, sc_error("websocket_error", "WebSocket transport failed"),
                                   DeliveryState::outcome_unknown}});
        return;
    }
    if (event != WEBSOCKET_EVENT_DATA || !received)
        return;
    // Control frames never masquerade as machine protocol messages.
    if (received->op_code >= 8)
        return;
    std::lock_guard<std::mutex> lock(self->mutex_);
    if (self->terminal_reported_.load())
        return;
    auto reject = [&] {
        self->overflow_.store(true);
        self->websocket_message_.clear();
        self->websocket_frame_active_ = false;
        self->websocket_fragmented_ = false;
    };
    if (received->payload_len < 0 || received->data_len < 0 || received->payload_offset < 0 ||
        (received->data_len && !received->data_ptr)) {
        reject();
        return;
    }
    if (received->payload_offset == 0) {
        if (self->websocket_frame_active_) {
            reject();
            return;
        }
        if (received->op_code == 0) {
            if (!self->websocket_fragmented_) {
                reject();
                return;
            }
        } else if (received->op_code == 1 || received->op_code == 2) {
            if (self->websocket_fragmented_) {
                reject();
                return;
            }
            self->websocket_message_.clear();
            self->websocket_binary_ = received->op_code == 2;
        } else {
            reject();
            return;
        }
        self->websocket_expected_ = received->payload_len;
        self->websocket_offset_ = 0;
        self->websocket_frame_active_ = true;
    }
    if (!self->websocket_frame_active_ || received->payload_len != int(self->websocket_expected_) ||
        received->payload_offset != int(self->websocket_offset_) ||
        size_t(received->data_len) > self->websocket_expected_ - self->websocket_offset_ ||
        size_t(received->data_len) > self->limits_.max_receive_bytes - self->websocket_message_.size()) {
        reject();
        return;
    }
    if (received->data_len)
        self->websocket_message_.insert(self->websocket_message_.end(), received->data_ptr,
                                        received->data_ptr + received->data_len);
    self->websocket_offset_ += received->data_len;
    if (self->websocket_offset_ == self->websocket_expected_) {
        self->websocket_frame_active_ = false;
        self->websocket_fragmented_ = !received->fin;
        if (received->fin) {
            if (self->websocket_binary_) {
                self->emit({0, TransportError{self->connection_key_,
                                              sc_error("unsupported_transport_frame",
                                                       "Machine channel accepts protocol text only"),
                                              DeliveryState::outcome_unknown}});
            } else
                self->emit({0, TransportData{self->connection_key_, std::move(self->websocket_message_)}});
            self->websocket_message_.clear();
        }
    }
} catch (const std::bad_alloc &) {
    AllocationBoundary::failed();
    static_cast<Transport *>(p)->overflow_.store(true);
} catch (const std::length_error &) {
    AllocationBoundary::failed();
    static_cast<Transport *>(p)->overflow_.store(true);
}
void Transport::poll() {
    if (overflow_.exchange(false)) {
        emit({0, TransportError{connection_key_,
                                sc_error("transport_overflow", "Incoming stream lost; session must resynchronize"),
                                DeliveryState::outcome_unknown}});
        connected_.store(false);
    }
    std::unique_lock<std::mutex> lock(mutex_, std::try_to_lock);
    if (!lock.owns_lock() || !uart_owned_)
        return;
    uart_event_t event{};
    unsigned events = 0;
    while (events++ < 8 && xQueueReceive(uart_events_, &event, 0) == pdTRUE) {
        if (event.type == UART_FIFO_OVF || event.type == UART_BUFFER_FULL || event.type == UART_PARITY_ERR ||
            event.type == UART_FRAME_ERR || event.type == UART_BREAK) {
            emit({0, TransportError{connection_key_,
                                    sc_error("serial_stream_error",
                                             "UART overflow/framing/parity/break requires protocol resynchronization"),
                                    DeliveryState::outcome_unknown}});
            connected_.store(false);
            return;
        }
    }
    Bytes bytes(std::min<size_t>(4096, limits_.max_receive_work_per_turn));
    int count = uart_read_bytes(uart_, bytes.data(), bytes.size(), 0);
    if (count > 0) {
        bytes.resize(count);
        emit({0, TransportData{connection_key_, std::move(bytes)}});
    }
}
Status Transport::close_now() {
    closing_.store(true);
    connected_.store(false);
    // Must run on I/O owner, never from a WebSocket callback.
    if (websocket_) {
        // Stop/destroy joins the owned event loop; closing_ rejects callbacks
        // until destroy succeeds, so a separate unregister cannot lose custody.
        const auto stopped = esp_websocket_client_stop(websocket_);
        if (stopped != ESP_OK && stopped != ESP_ERR_INVALID_STATE)
            return idf_status(stopped, "WebSocket stop");
        auto destroyed = idf_status(esp_websocket_client_destroy(websocket_), "WebSocket destroy");
        if (!destroyed.ok())
            return destroyed;
        websocket_ = nullptr;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    if (uart_owned_) {
        auto deleted = idf_status(uart_driver_delete(uart_), "UART driver delete");
        if (!deleted.ok())
            return deleted;
        uart_owned_ = false;
        uart_events_ = nullptr;
    }
    if (uart_pins_owned_ & 1) {
        auto s = idf_status(gpio_reset_pin(gpio_num_t(board_.profile().uart_tx)), "UART TX release");
        if (!s.ok())
            return s;
        uart_pins_owned_ &= ~1U;
    }
    if (uart_pins_owned_ & 2) {
        auto s = idf_status(gpio_reset_pin(gpio_num_t(board_.profile().uart_rx)), "UART RX release");
        if (!s.ok())
            return s;
        uart_pins_owned_ &= ~2U;
    }
    websocket_message_.clear();
    return {};
}
void Transport::close(const CloseTransport &request) {
    schedule(request.key, [this, request](const auto &) {
        auto s = close_now();
        if (s.ok())
            emit({0, TransportClosed{request.key}});
        else
            emit({0, TransportError{request.key, error(s), DeliveryState::outcome_unknown}});
    });
}
void Transport::cancel(RequestKey key) {
    executor_.cancel(operation_id(key));
}
Status Transport::shutdown() {
    return close_now();
}
} // namespace smoothie_control::platform
