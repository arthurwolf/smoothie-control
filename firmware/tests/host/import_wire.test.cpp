#include "sc_platform/import_wire.hpp"
#include "sc_platform/import_operation_ledger.hpp"
#include <cassert>
using namespace smoothie_control::platform;
int main() {
    ImportOperationLedger ledger;
    assert(ledger.lookup(9, 1).state == ImportOperationLedger::State::unknown);
    assert(ledger.admit(9, 1, "digest") == ImportOperationLedger::Admission::accepted);
    assert(ledger.lookup(9, 1).state == ImportOperationLedger::State::pending);
    assert(ledger.complete(9, 1, "ok"));
    assert(ledger.lookup(9, 1).state == ImportOperationLedger::State::complete);
    assert(ledger.lookup(9, 1).result == "ok");
    assert(ledger.acknowledge(9, 1));
    assert(ledger.lookup(9, 1).state == ImportOperationLedger::State::unknown);
    ImportWireRequest request;
    assert(parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "1", "00ff41"}, request));
    assert(request.transfer == 7 && request.sequence == 3 && request.offset == 0 && request.last);
    assert(request.payload == std::string("\0\xff" "A", 3));
    assert(parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "1", "-"}, request));
    assert(request.payload.empty() && request.last);
    assert(!parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "0", "-"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "1", "0"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "1", "gg"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "2", "00"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "18446744073709551616", "1", "00"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "chunk", "0", "3", "0", "1", "00"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "1", std::string(146, 'a')}, request));
    assert(parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "1", "@AP9B"}, request));
    assert(request.payload == std::string("\0\xff" "A", 3));
    assert(parse_import_wire({"debug", "sd-import", "path-fragment", "7", "3", "0", "@YQ=="}, request));
    assert(request.payload == "a");
    assert(parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "1", "@" + std::string(144,'A')}, request));
    assert(request.payload == std::string(108, '\0'));
    for (const char* invalid : {"@", "@AA", "@A?==", "@A===", "@AB==", "@AAB=", "@AA==AAAA"})
        assert(!parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "1", invalid}, request));
    assert(!parse_import_wire({"debug", "sd-import", "chunk", "7", "3", "0", "1", "@" + std::string(148,'A')}, request));
    assert(!parse_import_wire({"debug", "sd-import", "font-chunk", "8", "2", "0", "@AP9B"}, request));
    assert(parse_import_wire({"debug", "sd-import", "path-begin", "7", "4", "512"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "path-begin", "7", "4", "513"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "begin", "7", "1", "../escape", "100"}, request));
    // begin names the destination folder (interface id grammar, or the shared library).
    assert(parse_import_wire({"debug", "sd-import", "begin", "7", "1", "cnc-2", "100"}, request));
    assert(request.folder == "cnc-2" && request.length == 100);
    assert(parse_import_wire({"debug", "sd-import", "begin", "7", "1", "shared", "100"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "begin", "7", "1", "Cnc", "100"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "begin", "7", "1", "2cnc", "100"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "begin", "7", "1", ".incoming-cnc", "100"}, request));
    assert(!parse_import_wire({"debug", "sd-import", "begin", "7", "1", std::string(49, 'a'), "100"}, request));
    assert(parse_import_wire({"debug", "sd-import", "font-begin", "8", "1", "12", "1024", std::string(64,'a'), std::string(32,'b')}, request));
    assert(request.font.size==12 && request.font.length==1024 && request.font.sha256==std::string(64,'a') && request.font.staging_id==std::string(32,'b'));
    assert(!parse_import_wire({"debug", "sd-import", "font-begin", "8", "1", "13", "1024", std::string(64,'a'), std::string(32,'b')}, request));
    assert(!parse_import_wire({"debug", "sd-import", "font-begin", "8", "1", "12", "1024", std::string(64,'A'), std::string(32,'b')}, request));
    assert(parse_import_wire({"debug", "sd-import", "font-chunk", "8", "2", "0", "00ff41"}, request));
    assert(request.payload == std::string("\0\xff" "A", 3));
}
