// Private desktop host. Only the portable runtime, machine service and real
// painter run here. The parent owns storage, board identity and window focus.
#include "content.hpp"
#include "customization.hpp"
#include "machine.hpp"
#include "sc_platform/renderer.hpp"
#include <esp_timer.h>
#include <sstream>
#include <cmath>
#include <cstdlib>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

namespace bench {
using namespace smoothie_control::platform;
extern std::vector<std::uint16_t> pixels;
extern unsigned stride;

class Session {
    const Package package_;
    Customization customization_;
    bool media_busy_ = false;
    std::uint64_t media_refresh_ = 0;
    Renderer& renderer_;
    AssetCache& assets_;
    std::unique_ptr<Runtime> core_;
    std::shared_ptr<const RenderFrame> frame_;
    bool repaint_ = false;
    bool semantic_ = false;
    Controller board_;
    Object settings_, live_;
    std::optional<RequestKey> dialog_;
    unsigned overlay_ = 0;
    bool editing_ = false;
    std::map<std::pair<U32,U32>,std::string> origins_;
    std::optional<DialogResult> answer_;
    std::optional<RequestKey> pause_;
    std::optional<U32> touch_;
    std::uint64_t now_ = 0;
    std::string last_description_;

    void media(const std::string& action) {
        const JsonValue data=read_settings(BenchStream::request("media",action));
        media_busy_=wire::string_member(data,"state")=="busy";
        media_refresh_=clock_ms()+100;
        live_.insert_or_assign("bench_media",data);
    }

    bool media_command(const SettingWrite& write,std::optional<U32> active) {
        const auto state=core_->get_snapshot();
        const bool choose=write.key=="bench_program.choose";
        if (!choose && write.key!="bench_program.transfer") return false;
        const auto id=choose?"bench_choose":"bench_transfer";
        if (!active || !write.direct_activation || !write.origin || !frame_ ||
            write.origin->service!=Origin::Service::core || write.origin->session_id!=state.session_id ||
            write.origin->screen_instance_id!=active || state.screen_instance_id!=active ||
            write.origin->node_id!=id || write.origin->plugin_id || !board_.connected() ||
            state.screen_id!="bench-programs" || state.screen_path!="shared/bench-programs.yaml" ||
            write.value!=JsonValue(true) || media_busy_) return false;
        const auto visible=std::count_if(frame_->nodes.begin(),frame_->nodes.end(),[&](const auto& n) {
            return n.id==id && !n.decoration && n.interaction.enabled && !n.interaction.busy &&
                std::min(n.bounds.x+n.bounds.width,n.clip.x+n.clip.width)>std::max(n.bounds.x,n.clip.x) &&
                std::min(n.bounds.y+n.bounds.height,n.clip.y+n.clip.height)>std::max(n.bounds.y,n.clip.y);
        });
        if (visible!=1) return false;
        if (!choose && !board_.can_import()) {
            live_["bench_media"]=Object{{"state","error"},{"message","Wait for idle with no job selected. Choose the file again."}};
            return true;
        }
        media(choose?"choose":"transfer");
        return true;
    }

    void dispatch(CoreEvent event, std::optional<U32> activation = {}) {
        std::deque<std::pair<CoreEvent, std::optional<U32>>> work;
        work.emplace_back(std::move(event),activation);
        auto respond = [&](auto payload) {
            work.emplace_back(CoreEvent{0,std::move(payload)},std::nullopt);
        };
        for (unsigned count = 0; !work.empty(); ++count) {
            if (count >= 256 || work.size() > 256) throw std::runtime_error("Panel event limit");
            auto [current,active] = std::move(work.front());
            work.pop_front();
            current.now_ms = now_ = std::max(now_+1, clock_ms());
            if (auto* completed = std::get_if<CoreMachineCompleted>(&current.data)) {
                const auto delivery = completed->delivery_state == DeliveryState::acknowledged ? "acknowledged" :
                    completed->delivery_state == DeliveryState::not_sent ? "not_sent" : "outcome_unknown";
                const auto key=std::make_pair(completed->key.session_id,completed->key.request_id);
                const auto origin=origins_.find(key);
                Object result{{"ok", completed->result.ok},{"delivery",delivery},
                    {"session",double(key.first)},{"request",double(key.second)}};
                if (origin!=origins_.end()) {
                    result.emplace("control",origin->second);
                    origins_.erase(origin);
                }
                if (!completed->result.ok) {
                    result.emplace("code",completed->result.error.code);
                    result.emplace("message",completed->result.error.message);
                }
                if (pause_ && *pause_ == completed->key) {
                    live_["pause_request_result"] = result;
                    pause_.reset();
                }
                live_["machine_request_result"] = result;
                respond(HostRootChanged{"live",live_,{}});
                BenchStream::event("reply", wire::write_json(result));
            }
            if (std::holds_alternative<CoreMachineSnapshot>(current.data)) semantic_ = true;
            auto reply = core_->dispatch(current);
            if (!reply.ok) throw std::runtime_error(reply.error.code + ": " + reply.error.message);
            for (auto& effect : reply.value) {
                if (auto* r = std::get_if<ReadContent>(&effect)) {
                    auto data = customization_.load(package_,r->path,r->max_bytes);
                    if (data.empty()) respond(ContentFailed{r->key,sc_error("missing_content",r->path)});
                    else respond(ContentLoaded{r->key,r->path,std::move(data)});
                } else if (auto* r = std::get_if<Render>(&effect)) {
                    frame_ = r->shared;
                    repaint_ = semantic_ = true;
                } else if (auto* request = std::get_if<MachineRequestEffect>(&effect)) {
                    if (request->origin.node_id) {
                        if (origins_.size()>=128) throw std::runtime_error("Outstanding control request limit");
                        origins_.emplace(std::make_pair(request->key.session_id,request->key.request_id),*request->origin.node_id);
                    }
                    if (request->intent.kind == MachineIntent::Kind::job_pause) pause_ = request->key;
                    if (!board_.request(*request, active)) {
                        respond(CoreMachineCompleted{request->key,Result<JsonValue>::failure(
                            sc_error("not_sent","Check the board connection and activate the control again.")),
                            DeliveryState::not_sent});
                    }
                } else if (auto* modal = std::get_if<PlatformDialog>(&effect)) {
                    const auto key = modal->key;
                    const auto id = modal->dialog.id;
                    auto status = renderer_.show_dialog(std::move(modal->dialog),
                        [this,key](std::string dialog, JsonValue value) {
                            if (dialog_ && *dialog_ == key) {
                                dialog_.reset();
                                answer_ = DialogResult{key,std::move(dialog),std::move(value)};
                            }
                        });
                    if (status.ok()) {dialog_ = key; ++overlay_;}
                    else respond(DialogFailed{key,id,sc_error(status.code,status.message)});
                    semantic_ = true;
                } else if (auto* cancel = std::get_if<smoothie_control::Cancel>(&effect)) {
                    if (dialog_ && *dialog_ == cancel->key) {
                        renderer_.cancel_dialog();
                        dialog_.reset();
                        semantic_ = true;
                    } else board_.cancel(cancel->key);
                } else if (auto* write = std::get_if<SettingWrite>(&effect)) {
                    if (write->key.compare(0,14,"bench_program.")==0) {
                        if (media_command(*write,active)) respond(HostRootChanged{"live",live_,{}});
                        else respond(HostRootChanged{"settings",settings_,{{write->key,"Use the visible program controls."}}});
                    } else respond(update_settings(settings_,*write));
                } else if (auto* sound = std::get_if<SoundRequest>(&effect)) {
                    const auto tone = sound->tone.value_or(Tone{700,28});
                    BenchStream::event("tone",wire::write_json(Object{
                        {"hz",tone.frequency_hz},{"ms",tone.duration_ms}}));
                    respond(SoundCompleted{sound->key,Result<JsonValue>::success(JsonValue{})});
                } else if (auto* plugin = std::get_if<CorePluginRequest>(&effect)) {
                    respond(PluginFinished{plugin->key,Result<JsonValue>::failure(
                        sc_error("plugin_unavailable","This screen needs an external plugin."))});
                } else if (auto* edit = std::get_if<ScreenEdit>(&effect)) {
                    respond(CoreScreenEditCompleted{edit->key,customization_.commit(package_,*edit,core_->get_snapshot())});
                }
            }
        }
    }

    void route(InputEvent input) {
        using K = InputEvent::Kind;
        const auto instance = core_->get_snapshot().screen_instance_id;
        if (input.kind == K::pointer_down) touch_ = instance;
        if (input.kind == K::pointer_up && touch_ != instance) input.kind = K::pointer_cancel;
        if (input.kind == K::pointer_up || input.kind == K::pointer_cancel) touch_.reset();
        input.timestamp = now_+1;
        if (renderer_.dialog_input(input)) {
            if (answer_) {
                auto result = std::move(*answer_);
                answer_.reset();
                dispatch(CoreEvent{0,std::move(result)},instance);
            }
            semantic_ = true;
            return;
        }
        if (!renderer_.alarm_overlay_visible() && !renderer_.input_owner(instance,std::nullopt)) return;
        if (renderer_.content_input(input,[this,instance](InputEvent entry) {
                if (core_->get_snapshot().screen_instance_id == instance)
                    dispatch(CoreEvent{0,CoreInput{std::move(entry)}},instance);
            })) {
            semantic_ = true;
            return;
        }
        const bool activated = input.kind == K::pointer_up || input.kind == K::activate;
        dispatch(CoreEvent{0,CoreInput{std::move(input)}},activated ? instance : std::nullopt);
    }

    void input(const std::string& step) {
        auto sep = step.find(':');
        auto verb = step.substr(0,sep);
        const auto arg = step.substr(sep+1);
        using K = InputEvent::Kind;
        if (verb == "tick") return;
        if (verb == "media") {
            if (!board_.connected() || dialog_ || renderer_.text_entry_active()) return;
            media("status");
            dispatch(CoreEvent{0,HostRootChanged{"live",live_,{}}});
            if (core_->get_snapshot().screen_id!="bench-programs")
                dispatch(CoreEvent{0,CoreNavigate{"shared/bench-programs.yaml"}});
            return;
        }
        if (verb == "menu" || verb == "home" || verb == "back") {
            GestureAction g;
            using G = GestureAction::Kind;
            g.kind = verb == "home" ? G::home : verb == "back" ? G::history_back : G::screen_context_menu;
            dispatch(CoreEvent{0,CoreGesture{g}});
            return;
        }
        InputEvent in;
        if (verb == "key" || verb == "text") {
            in.source = InputEvent::Source::keyboard;
            // Activate selects an on-screen key. The editor needs the physical Enter event.
            in.kind = verb == "text" ? K::text :
                arg == "Enter" && !renderer_.text_entry_active() ? K::activate :
                arg == "Tab" ? K::focus_next : arg == "BackTab" ? K::focus_previous :
                arg == "Escape" ? K::back : K::key;
            in.pressed = true;
            if (verb == "text") in.text = arg;
            else in.key = arg;
            route(in);
            return;
        }
        const auto n = std::sscanf(arg.c_str(),"%lf,%lf,%lf",&in.x,&in.y,&in.dy);
        if (n < 2 || !(in.x >= 0 && in.y >= 0 && in.x < stride && in.y < pixels.size()/stride))
            throw std::runtime_error("Input outside panel");
        in.source = InputEvent::Source::touch;
        if (verb == "tap" || verb == "down") {
            in.kind = K::pointer_down;
            in.pressed = true;
            route(in);
            if (verb == "down") return;
            in.pressed = false;
        }
        if (verb == "tap" || verb == "up") in.kind = K::pointer_up;
        else if (verb == "move") { in.kind = K::pointer_move; in.pressed = true; }
        else if (verb == "cancel") in.kind = K::pointer_cancel;
        else if (verb == "wheel" && n == 3 && std::isfinite(in.dy)) {
            in.source = InputEvent::Source::pointer;
            in.kind = K::scroll;
            in.delta = in.dy;
        } else throw std::runtime_error("Unknown panel input");
        route(in);
    }

    void paint() {
        if (!frame_) throw std::runtime_error("No frame in the selected screen package");
        if (repaint_) {
            renderer_.interface_id(package_.id);
            std::set<std::string> seen;
            auto asset = [&](AssetReference ref) {
                if (!seen.insert(ref.path).second || assets_.find(ref)) return;
                auto data = package_.read(ref.path,4u << 20);
                if (data.empty()) throw std::runtime_error("Missing panel asset " + ref.path);
                const auto digest = sha256_hex(data.data(), data.size());
                std::shared_ptr<AssetCache::Entry> entry;
                auto status = assets_.ingest(ref, digest, std::move(data), entry);
                if (!status.ok()) throw std::runtime_error(ref.path + ": " + status.message);
            };
            for (const auto& node : frame_->nodes) {
                if (node.asset) asset(*node.asset);
                for (const auto& d : node.draw)
                    if (d.kind == DrawPrimitive::Kind::image) asset({package_.id,d.asset});
            }
            auto status = renderer_.present(frame_);
            if (!status.ok()) throw std::runtime_error(status.code + ": " + status.message);
            repaint_ = false;
        }
        for (int i = 0; i < 32; ++i) {
            renderer_.tick();
            if (renderer_.frame_flushed()) break;
        }
        if (semantic_) {
            const bool editing = renderer_.text_entry_active();
            if (editing && !editing_) ++overlay_;
            editing_ = editing;
            auto current = describe(renderer_,core_->get_snapshot(),board_.connected(),
                dialog_.has_value() || renderer_.text_entry_active(),media_busy_,overlay_,board_.observed());
            if (current != last_description_) BenchStream::event("view",current);
            last_description_ = std::move(current);
            semantic_ = false;
        }
    }

public:
    Session(fs::path directory, Renderer& renderer, AssetCache& cache)
        : package_(directory),renderer_(renderer),assets_(cache) {}

    void run(const fs::path& theme, unsigned height, std::optional<MachineConfig> binding) {
        RuntimeConfig cfg;
        cfg.viewport.width = stride;
        cfg.viewport.height = height;
        cfg.registry = &generated_component_registry();
        cfg.measurement_port = &renderer_;
        cfg.capabilities = {{"input_touch",true},{"input_keyboard",true}};
        cfg.request_toasts = true;
        auto decoded = decode_theme(bytes(theme,1 << 20),cfg.limits,"theme.yaml");
        if (!decoded.ok) throw std::runtime_error(decoded.error.message);
        cfg.theme = std::move(decoded.value);
        renderer_.theme_tokens(cfg.theme);
        renderer_.entry_controls(ControlScheme::none,true);
        auto created = create_runtime(cfg);
        if (!created.ok) throw std::runtime_error(created.error.message);
        core_ = std::move(created.value);
        settings_ = read_settings(BenchStream::preferences());
        dispatch(CoreEvent{0,CoreStart{package_.id,"home.yaml"}});
        dispatch(CoreEvent{0,HostRootChanged{"settings",settings_,{}}});
        if (binding) board_.start(std::move(*binding),[this](CoreEvent event){
            semantic_ = true;
            dispatch(std::move(event));
        });
        BenchStream stream;
        std::string step;
        do {
            host_time_us.store(1000000+1000*clock_ms());
            board_.tick();
            if (media_busy_ && clock_ms()>=media_refresh_) {
                media("status");
                dispatch(CoreEvent{0,HostRootChanged{"live",live_,{}}});
            }
            if (!step.empty()) input(step);
            dispatch(CoreEvent{0,Tick{}});
            paint();
            stream.publish(pixels,stride,height);
        } while (stream.next(step,stride,height));
        board_.close();
        core_->dispatch(CoreEvent{now_+1,Shutdown{}});
        core_->dispose();
    }
};

int start(const std::vector<std::string>& args) {
    if ((args.size() != 9 && args.size() != 18 && args.size() != 21) || args[1] != "--run" || args[3] != "home.yaml" ||
        args[7] != "--theme" || (args.size() >= 18 && (args[9] != "--board" || args[14] != "--temperatures")))
        throw std::runtime_error("Expected a private Smoothie Bench panel invocation");
    const unsigned w = std::stoul(args[5]), h = std::stoul(args[6]);
    if (!((w == 800 && h == 480) || (w == 640 && h == 172) || (w == 600 && h == 450)))
        throw std::runtime_error("Unsupported panel dimensions");
    std::optional<MachineConfig> binding;
    if (args.size() >= 18) {
        const auto mask = std::stoul(args[12]);
        if (mask > 15 || (args[13] != "1" && args[13] != "0"))
            throw std::runtime_error("Invalid board output profile");
        const auto outputs = static_cast<unsigned>(mask);
        const auto limits = Temperatures::parse(outputs,args[15],args[16],args[17]);
        binding = profile(args[10],args[11],outputs,args[13] == "1",limits);
        // Set only by the private parent after exact simulator identity match.
        // Never let the opt-in change a normal physical or heater profile.
        if (const char* requested = std::getenv("IRIS_PRIVATE_PANEL_REALTIME_STATUS_URL")) {
            const std::string prefix="ws://127.0.0.1:", suffix="/command";
            const auto& url=args[10];
            const bool shape=url.size()>prefix.size()+suffix.size() && url.rfind(prefix,0)==0 &&
                url.compare(url.size()-suffix.size(),suffix.size(),suffix)==0;
            const auto digits=shape?url.substr(prefix.size(),url.size()-prefix.size()-suffix.size()):std::string{};
            unsigned port=0;
            bool valid_port=!digits.empty() && digits.size()<=5 && digits.front()!='0';
            for(char c:digits) {if(c<'0'||c>'9'){valid_port=false;break;}port=port*10+unsigned(c-'0');}
            valid_port=valid_port&&port>0&&port<=65535;
            if (url != requested || !valid_port ||
                args[11] != "XYZ" || outputs != 0 || args[13] != "0" || args.size() != 18)
                throw std::runtime_error("Invalid private realtime status identity");
            binding->profile.capabilities["protocol.realtime_status_no_ack"] = true;
        }
        if (args.size() == 21) {
            if (args[18] != "--filament-build") throw std::runtime_error("Expected filament profile");
            enable_filament(binding->profile, args[19], args[20]);
        }
    }
    stride = w;
    pixels.assign(size_t(w)*h,0);
    BoardProfile p;
    p.id = "smoothie-bench";
    p.complete = true;
    p.emulated = true;
    p.round_panel = false;
    p.width = w;
    p.height = h;
    Board board{p};
    Volume store{board};
    AssetCache assets{store,4u << 20};
    Diagnostics diagnostics;
    Renderer renderer{board,assets,diagnostics};
    const auto initialized = board.initialize(true);
    if (!initialized.ok()) throw std::runtime_error("Panel board " + initialized.code + ": " + initialized.message);
    const auto display = renderer.initialize(8);
    if (!display.ok()) throw std::runtime_error("Panel renderer " + display.code + ": " + display.message);
    Session(fs::u8path(args[2]),renderer,assets).run(fs::u8path(args[8]),h,std::move(binding));
    return renderer.shutdown().ok() ? 0 : 3;
}
} // namespace bench

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    _setmode(_fileno(stdin),_O_BINARY);
    _setmode(_fileno(stdout),_O_BINARY);
#else
int main(int argc, char** argv) {
#endif
    try {
        std::vector<std::string> args;
        for (int i=0; i<argc; ++i) args.push_back(std::filesystem::path(argv[i]).u8string());
        return bench::start(args);
    } catch (const std::exception& e) {
        BenchStream::event("error",e.what());
        return 2;
    }
}
