#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <cctype>
#include <utility>
namespace f01_v4 {
// Diagnostic-only pure decision model. Not linked into product/runtime.
// Trust boundary: only the existing verified, isolated private runner/adapter
// may construct a Scope or Typed event. Do not derive trust from these fields
// alone, UI state, raw observer text, or an ordinary production profile.
struct Identity {
 std::string runner_instance, board, firmware_sha, backend_instance, host_clock, server_sha, sim_sha, build_sha, images_sha;
 std::uint64_t backend_pid=0, backend_start=0, panel_session=0, connection_epoch=0;
 bool operator==(const Identity& b)const {
  return std::tie(runner_instance,board,firmware_sha,backend_instance,host_clock,server_sha,sim_sha,build_sha,images_sha,backend_pid,backend_start,panel_session,connection_epoch)==
         std::tie(b.runner_instance,b.board,b.firmware_sha,b.backend_instance,b.host_clock,b.server_sha,b.sim_sha,b.build_sha,b.images_sha,b.backend_pid,b.backend_start,b.panel_session,b.connection_epoch);
 }
};
struct File {
 std::string path, digest;
 std::uint64_t bytes=0;
 bool operator==(const File& b)const{return path==b.path&&digest==b.digest&&bytes==b.bytes;}
};
struct Scope {
 bool exact_private_runner=false, pinned_backend_verified=false, exclusive_single_job=false, independent_pose_source=false;
 Identity identity;
 File expected_file; // existing independently verified upload receipt, not supplied by selection event
};
enum class Source { unchecked, controller_typed, controller_async_eof, verified_local_dispatch, independent_simulator, internal_guard };
enum class Kind { selected, start_submitted, start_acked, named_timing, soft_stale, hard_stale,
 done, not_playing, machine_mode, quiet, mutation, alarm, stop, cancel, disconnect, timeout, ownership_lost };
struct Event {
 Identity identity;
 std::uint64_t seq=0,ms=0;
 Kind kind; Source source=Source::unchecked;
 bool exact=false; // typed matched terminal response / verified dispatch/fixture event
 File file;
 std::uint64_t request=0, elapsed_s=0;
 std::string named_path, mode;
 // Independent simulator sample in the same verified host monotonic domain.
 // quiet_ms measured by independent process, not by panel or simulated report.
 std::uint64_t simulator_sample_seq=0, simulator_sample_ms=0, quiet_ms=0;
 bool simulator_fresh=false, pose_valid=false, expected_park_verified=false;
};
enum class Phase { disabled, ready, selected, submitted, acknowledged, named, eof, verified, invalid };
struct Proof {
 Identity identity; File file;
 std::uint64_t start_request, start_ms, named_ms, eof_ms, not_playing_ms, idle_ms, quiet_sample_seq, quiet_sample_ms, verified_ms;
};
class Witness {
 static constexpr std::uint64_t hard_ms=90000, fresh_ms=3000;
 static constexpr const char* board="generic_corexy_pen_plotter_400_item_5";
 static constexpr const char* path="/sd/gcode/plotter-reference.gcode";
 static constexpr const char* firmware="97ed8364300f9075685e7f0913df896118ca05ae92bc3a230e28743528e8defe"; // exact pinned firmware binary
 Scope scope_; Phase phase_=Phase::disabled; File file_;
 std::uint64_t last_seq_=0,last_ms_=0,start_request_=0,start_ms_=0,named_ms_=0,elapsed_=0,eof_ms_=0;
 std::optional<std::uint64_t> not_playing_,idle_;
 std::uint64_t last_simulator_sample_seq_=0,last_simulator_sample_ms_=0;
 bool soft_stale_=false;
 static bool sha(const std::string& s){if(s.size()!=64)return false;for(unsigned char c:s)if(!std::isxdigit(c))return false;return true;}
 bool valid_file(const File& f)const{return f.path==path&&sha(f.digest)&&f.bytes>0&&f==scope_.expected_file;}
 void invalid(){phase_=Phase::invalid;not_playing_.reset();idle_.reset();}
 bool valid_event(const Event& e) {
  if(!(e.identity==scope_.identity)||e.seq<=last_seq_||e.ms<last_ms_||!e.exact){invalid();return false;}
  last_seq_=e.seq;last_ms_=e.ms;
  if(start_request_&&(e.ms<start_ms_||e.ms-start_ms_>=hard_ms)){invalid();return false;}
  return true;
 }
 bool source(const Event& e,Source wanted){if(e.source!=wanted){invalid();return false;}return true;}
 bool fresh(std::uint64_t now,const std::optional<std::uint64_t>& t)const{return t&&now>=*t&&now-*t<fresh_ms;}
public:
 explicit Witness(Scope s):scope_(std::move(s)) {
  const auto& i=scope_.identity;
  if(scope_.exact_private_runner&&scope_.pinned_backend_verified&&scope_.exclusive_single_job&&scope_.independent_pose_source&&
     i.board==board&&sha(i.firmware_sha)&&i.firmware_sha==firmware&&
     i.server_sha=="03099690eb428050478990095b38b6a8dd53d577a86f877d4ab7a2e952d1da6a"&&
     i.sim_sha=="36f425e8a5784a82f2f8be15fa52fb236a50b5b267014a06186eb50ababe1867"&&
     i.build_sha=="9e0f2ffc28165d0d7c8ff4ada3f96896c228f6b9df90ff86adfe6b739e9b259b"&&
     i.images_sha=="4f7cad696ba2a428bb0bb304632d240719937831d2b1424d11b777c9580e470a"&&
     valid_file(scope_.expected_file)&&!i.runner_instance.empty()&&!i.backend_instance.empty()&&!i.host_clock.empty()&&i.backend_pid&&i.backend_start&&i.panel_session&&i.connection_epoch)phase_=Phase::ready;
 }
 Phase phase()const{return phase_;}
 // Caller supplies current trusted monotonic clock; no affirmative hint during silent expiry.
 bool correlation_only_after_soft_stale(std::uint64_t now)const{
  return soft_stale_&&phase_==Phase::named&&now>=last_ms_&&now>=start_ms_&&now-start_ms_<hard_ms;
 }
 // A Proof is returned once only. No API can retain or synthesize Running,
 // clear playback_disputed, grant operation authority, or publish Complete.
 // Integration must independently preserve these normal runtime semantics.
 std::optional<Proof> observe(const Event& e) {
  if(phase_==Phase::disabled||phase_==Phase::invalid||phase_==Phase::verified)return {};
  if(!valid_event(e))return {};
  switch(e.kind) {
   case Kind::mutation:case Kind::alarm:case Kind::stop:case Kind::cancel:case Kind::disconnect:case Kind::timeout:case Kind::ownership_lost:case Kind::hard_stale:invalid();return {};
   case Kind::selected:
    if(!source(e,Source::controller_typed)||phase_!=Phase::ready||!valid_file(e.file)){invalid();return {};}
    file_=e.file;phase_=Phase::selected;return {};
   case Kind::start_submitted:
    if(!source(e,Source::verified_local_dispatch)||phase_!=Phase::selected||!(e.file==file_)||e.request==0){invalid();return {};}
    start_request_=e.request;start_ms_=e.ms;phase_=Phase::submitted;return {};
   case Kind::start_acked:
    if(!source(e,Source::controller_typed)||phase_!=Phase::submitted||e.request!=start_request_||!(e.file==file_)){invalid();return {};}
    phase_=Phase::acknowledged;return {};
   case Kind::named_timing:
    if(!source(e,Source::controller_typed)||(phase_!=Phase::acknowledged&&phase_!=Phase::named)||e.named_path!=file_.path||(phase_==Phase::named&&e.elapsed_s<elapsed_)){invalid();return {};}
    named_ms_=e.ms;elapsed_=e.elapsed_s;phase_=Phase::named;return {};
   case Kind::soft_stale:
    if(!source(e,Source::internal_guard)||(phase_!=Phase::named&&phase_!=Phase::eof)){invalid();return {};}
    soft_stale_=true;not_playing_.reset();idle_.reset();return {};
   case Kind::done:
    if(!source(e,Source::controller_async_eof)||phase_!=Phase::named){invalid();return {};}
    phase_=Phase::eof;eof_ms_=e.ms;not_playing_.reset();idle_.reset();return {};
   case Kind::not_playing:
    // Only terminal, ACK-matched, typed job_progress result after actual EOF.
    if(!source(e,Source::controller_typed)||phase_!=Phase::eof||e.ms<eof_ms_){invalid();return {};}
    not_playing_=e.ms;return {};
   case Kind::machine_mode:
    if(!source(e,Source::controller_typed))return {};
    if(e.mode=="Alarm"||e.mode.rfind("Alarm:",0)==0){invalid();return {};}
    if(phase_==Phase::eof){if(e.mode=="Idle")idle_=e.ms;else {idle_.reset();not_playing_.reset();}}
    return {};
   case Kind::quiet:
    if(!source(e,Source::independent_simulator))return {};
    // Consume even unsuccessful independent samples. No reuse or regression.
    if(!e.simulator_sample_seq||e.simulator_sample_seq<=last_simulator_sample_seq_||
       e.simulator_sample_ms<last_simulator_sample_ms_||e.simulator_sample_ms>e.ms){invalid();return {};}
    last_simulator_sample_seq_=e.simulator_sample_seq;last_simulator_sample_ms_=e.simulator_sample_ms;
    if(phase_!=Phase::eof||!fresh(e.ms,not_playing_)||!fresh(e.ms,idle_)||
       !e.simulator_fresh||!e.pose_valid||!e.expected_park_verified||e.quiet_ms<250||!e.simulator_sample_seq||
       e.simulator_sample_ms<e.quiet_ms||e.simulator_sample_ms-e.quiet_ms<eof_ms_||e.simulator_sample_ms<*not_playing_||e.simulator_sample_ms<*idle_||
       e.simulator_sample_ms>e.ms||e.ms-e.simulator_sample_ms>=fresh_ms)return {};
    phase_=Phase::verified;
    return Proof{scope_.identity,file_,start_request_,start_ms_,named_ms_,eof_ms_,*not_playing_,*idle_,e.simulator_sample_seq,e.simulator_sample_ms,e.ms};
  }
  invalid();return {};
 }
};
}
