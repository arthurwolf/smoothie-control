"""Characterize the actual USB task against the pinned TinyUSB event loop.

Run through ni-build, passing a TinyUSB source tree and the platform source tree.
Hardware callbacks are synthetic; event admission and the product CDC pump are
extracted unchanged from their actual sources. A stalled individual callback is
outside this finite-event-batch regression.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess


def braced(source, declaration):
    start = source.index(declaration)
    opening = source.index('{', start)
    depth = 0
    for index in range(opening, len(source)):
        depth += (source[index] == '{') - (source[index] == '}')
        if depth == 0:
            return source[start:index + 1]
    raise ValueError('Unterminated source declaration: ' + declaration)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--platform-root', required=True, type=Path)
    parser.add_argument('--tinyusb-root', required=True, type=Path)
    args = parser.parse_args()
    vendor = (args.tinyusb_root / 'device/usbd.c').read_bytes()
    options = (args.tinyusb_root / 'tusb_option.h').read_bytes()
    # Espressif tinyusb 0.21.0~2 registry archive 3c694d7732e91001d473309d139161de3929e11e280d1a2b77e9a1efd92a7f4f.
    assert hashlib.sha256(vendor).hexdigest() == '38de54351d81878e6543f2b022d0c39f45d28c8f0888491796398dec45e727be'
    assert hashlib.sha256(options).hexdigest() == '68b3ac79125d8d5f121f0d365b9bf37b56c3c4ec1057012d55051bda35ce44cf'
    vendor = vendor.decode()
    start = vendor.index('  for (unsigned epr = 0;; epr++) {')
    end = vendor.index('#if CFG_TUSB_DEBUG', start)
    event_admission = vendor[start:end]
    default_limit = re.search(r'#ifndef CFG_TUD_TASK_EVENTS_PER_RUN\n.*?#endif', options.decode(), re.S).group()
    product = (args.platform_root / 'system/usb_device.cpp').read_text()
    queue = braced(product, 'struct ByteQueue') + ';'
    task = braced(product, 'void usb_task(void*)')
    config = args.platform_root / 'include/tusb_config.h'
    prelude = r'''
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <mutex>
#define TU_LOG_USBD(...) ((void)0)
struct dcd_event_t { unsigned sequence; };
unsigned remaining=0, processed=0, rx_pumps=0, tx_pumps=0;
int _usbd_q=0, stopped=1;
bool osal_queue_receive(int, dcd_event_t* event, uint32_t) {
    if (!remaining) return false;
    --remaining; event->sequence=++processed; return true;
}
void process_event(dcd_event_t event) { assert(event.sequence==processed); }
'''
    transport = r'''
std::mutex queue_mutex;
ByteQueue receive_queue,transmit_queue;
std::atomic<bool> running{true},connected{true},reset_queues{false},stack_detached{false};
std::atomic<bool> output_drained{false};
std::atomic<uint32_t> output_epoch{0},output_discard_epoch{0};
bool payload_completed=true,payload_in_flight=false;
bool tud_cdc_connected() { return true; }
void mtp_pump_events() {}
void tud_cdc_read_flush() {}
void tud_cdc_write_clear() {}
unsigned tud_cdc_available() { return 4; }
unsigned tud_cdc_read(uint8_t* bytes,size_t count) {
    if (processed>1) std::cerr << "CDC receive starved behind " << processed << " queued USB events\n";
    assert(processed<=1); assert(count>=4); ++rx_pumps;
    std::memcpy(bytes,"ping",4); return 4;
}
unsigned tud_cdc_write_available() { return CFG_TUD_CDC_TX_BUFSIZE; }
size_t tud_cdc_write(const uint8_t* bytes,size_t count) {
    assert(processed<=1); assert(rx_pumps==1); assert(count==1 && bytes[0]=='a');
    ++tx_pumps; return count;
}
void tud_cdc_write_flush() { running.store(false); }
void tud_disconnect() {}
bool tusb_deinit(int) { return true; }
void xSemaphoreGive(int value) { assert(value==1); }
void vTaskDelete(void*) {}
'''
    checks = r'''
void run_case(unsigned backlog,unsigned expected_events) {
    remaining=backlog; processed=rx_pumps=tx_pumps=0; running.store(true);
    receive_queue.clear(); transmit_queue.clear();
    const uint8_t acknowledgement='a'; transmit_queue.push(&acknowledgement,1);
    usb_task(nullptr);
    assert(processed==expected_events && rx_pumps==1 && tx_pumps==1);
    assert(remaining==backlog-expected_events && transmit_queue.count==0);
    uint8_t received[4]{}; assert(receive_queue.pop(received,4)==4);
    assert(std::memcmp(received,"ping",4)==0);
}
int main() {
    ByteQueue queue;
    std::array<uint8_t,8192> pattern{}, output{};
    for(size_t i=0;i<pattern.size();++i)pattern[i]=uint8_t(i%251);
    assert(queue.push(pattern.data(),8190)==8190);
    assert(queue.pop(output.data(),8189)==8189);
    assert(queue.push(pattern.data(),pattern.size())==8191);
    assert(queue.push(pattern.data(),1)==0);
    queue.peek(output.data(),512);
    assert(output[0]==pattern[8189]);
    assert(std::memcmp(output.data()+1,pattern.data(),511)==0);
    queue.consume(2); // TinyUSB accepted only two bytes of the peeked span.
    assert(queue.pop(output.data(),output.size())==8190);
    assert(std::memcmp(output.data(),pattern.data()+1,8190)==0);
    assert(queue.pop(output.data(),1)==0);
    run_case(64,1); // A permanently busy burst must not defer CDC until batch 16.
    run_case(0,0);  // No USB event must not prevent queued console traffic.
    std::cout << "USB event fairness: busy and idle CDC RX/TX cases passed\n";
}
'''
    job = os.environ.get('NI_BUILD_REMOTE_JOB', '')
    if not re.fullmatch('[0-9a-f]{32}', job):
        raise ValueError('Run this compiling fixture as a whole ni-build job')
    root = Path('/data') / ('smoothie-usb-event-fairness-' + job)
    root.mkdir()
    (root / '.scratch-reaper').touch()
    try:
        unit = root / 'fairness.cpp'
        unit.write_text('#include ' + json.dumps(str(config.resolve())) + '\n' + default_limit + '\n' +
                        prelude + '\nvoid tud_task_ext(uint32_t timeout_ms,bool) {\n' +
                        event_admission + '\nprocess_event(event);\n}\n}\n' + queue + '\n' +
                        transport + '\n' + task + '\n' + checks)
        subprocess.run(['g++', '-std=c++20', '-Wall', '-Wextra', '-Werror', '-pthread',
                        str(unit), '-o', str(root / 'fairness')], check=True)
        subprocess.run([str(root / 'fairness')], check=True, timeout=10)
    finally:
        shutil.rmtree(root)


if __name__ == '__main__':
    main()
