#pragma once
#include "import_fingerprint.hpp"
#include "import_operation_ledger.hpp"
#include "import_wire.hpp"
#include <functional>
#include <utility>

namespace smoothie_control::platform {
// Scheduler-owned admission and retry tracking. The submitter must deliver
// completions back to this same owner; this class never accesses storage.
// A rejected submission must not call complete, and an accepted submission
// must eventually report its actual result or remain unknown after shutdown.
class ImportCommandController {
public:
    using Submit = std::function<bool(const ImportWireRequest&)>;
    explicit ImportCommandController(Submit submit,bool font_enabled=false):submit_(std::move(submit)),font_enabled_(font_enabled) {}
    std::string command(const std::vector<std::string>& args) {
        if (args.size()<2 || args[1]!="sd-import") return {};
        ImportWireRequest request;
        if (!parse_import_wire(args, request)) return "ERR syntax";
        if (request.operation=="enable") { enabled_=true; return "OK enabled"; }
        if (!enabled_) return "ERR disabled";
        if (request.operation=="state")
            return "OK last="+std::to_string(last_transfer_)+" active="+std::to_string(ledger_.active_transfer());
        if (request.operation=="status") {
            const auto state=ledger_.lookup(request.transfer,request.sequence);
            if (state.state==ImportOperationLedger::State::pending) return "OK pending";
            if (state.state==ImportOperationLedger::State::complete) return "OK complete result="+state.result;
            return "ERR unknown";
        }
        if (request.operation=="ack") {
            if (!ledger_.acknowledge(request.transfer,request.sequence)) return "ERR unknown_or_pending";
            if (closed_transfer_ && ledger_.empty()) {
                last_transfer_=closed_transfer_;
                closed_transfer_=0;
                ledger_=ImportOperationLedger{};
            }
            return "OK acknowledged";
        }
        if (request.transfer<=last_transfer_) return "ERR replay";
        if (closed_transfer_==request.transfer && request.sequence>close_sequence_) return "ERR closed";
        // Other operations remain disabled until their retry contracts are implemented.
        if (request.operation!="begin" && request.operation!="path-begin" && request.operation!="path-fragment" &&
            request.operation!="chunk" && request.operation!="publish" && request.operation!="abort" &&
            !(font_enabled_ && (request.operation=="font-begin" || request.operation=="font-chunk"))) return "ERR unsupported";
        auto fingerprint=request.operation=="font-begin" || request.operation=="font-chunk"
            ? import_mutation_fingerprint(request.operation,
                {std::to_string(request.transfer),std::to_string(request.sequence),std::to_string(request.font.size),
                 std::to_string(request.font.length),request.font.sha256,request.font.staging_id,
                 std::to_string(request.offset),request.payload})
            : import_mutation_fingerprint(request.operation,
                {std::to_string(request.transfer),std::to_string(request.sequence),request.folder,
                 std::to_string(request.length),std::to_string(request.offset),request.payload,request.last ? "1" : "0"});
        const auto admission=ledger_.admit(request.transfer,request.sequence,std::move(fingerprint));
        using Admission=ImportOperationLedger::Admission;
        switch (admission) {
        case Admission::pending: return "OK pending";
        case Admission::completed: return "OK complete result="+ledger_.lookup(request.transfer,request.sequence).result;
        case Admission::conflict: return "ERR conflict";
        case Admission::busy: return "ERR busy";
        case Admission::replay: return "ERR replay";
        case Admission::full: return "ERR full";
        case Admission::invalid: return "ERR invalid";
        case Admission::accepted: break;
        }
        if (request.operation=="publish" || request.operation=="abort") { close_transfer_=request.transfer; close_sequence_=request.sequence; }
        if (!submit_ || !submit_(request)) {
            ledger_.complete(request.transfer,request.sequence,"busy");
            return "OK complete result=busy";
        }
        return "OK pending";
    }
    bool complete(uint64_t transfer,uint64_t sequence,const std::string& result) {
        if (result.empty() || result.size()>64) return false;
        for (char c:result)
            if (!((c>='a'&&c<='z') || (c>='0'&&c<='9') || c=='_')) return false;
        if (!ledger_.complete(transfer,sequence,result)) return false;
        if (transfer==close_transfer_ && sequence==close_sequence_ && result=="ok") closed_transfer_=transfer;
        return true;
    }
private:
    Submit submit_;
    ImportOperationLedger ledger_;
    uint64_t last_transfer_=0, close_transfer_=0, close_sequence_=0, closed_transfer_=0;
    bool enabled_=false;
    bool font_enabled_=false;
};
}
