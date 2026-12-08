#pragma once
#include <smoothie_control/contracts.hpp>

namespace smoothie_control {

/** Edit state shared by both hosts. The host owns transport and candidate preflight. */
class ScreenAiEditSession {
public:
 enum class Scope { all_versions, current_version };
 struct Attempt {
  std::uint64_t sequence;
  Scope scope;
  std::string instruction;
  Bytes input;
 };

 explicit ScreenAiEditSession(OpenScreenAiEditor target, Bytes source, std::optional<Bytes> base = std::nullopt)
     : target_(std::move(target)), effective_(std::move(source)), base_(std::move(base)),
       scope_(target_.parameters.empty()?Scope::all_versions:Scope::current_version) {}

 const OpenScreenAiEditor& target()const{return target_;}
 Scope scope()const{return scope_;}
 const Bytes& base()const{return base_?*base_:effective_;}
 const Bytes& original()const{return scope_==Scope::all_versions&&base_?*base_:effective_;}
 const std::optional<Bytes>& candidate()const{return candidate_;}
 bool pending()const{return pending_;}
 bool can_apply()const{return !closed_&&!pending_&&candidate_&&*candidate_!=original();}

 Result<void> select_scope(Scope scope){
  if(closed_||last_)return Result<void>::failure(sc_error("edit_busy","Scope is fixed after the first request"));
  if(scope==Scope::current_version&&target_.parameters.empty())
   return Result<void>::failure(sc_error("edit_scope","This screen has no parameter versions"));
  scope_=scope;
  return Result<void>::success();
 }

 Result<Attempt> generate(std::string instruction);

 Result<Attempt> retry(){
  if(!last_)return Result<Attempt>::failure(sc_error("edit_retry","There is no request to retry"));
  return start(*last_);
 }

 // Only call after the candidate has passed local admission and preview compilation.
 bool accept_preview(std::uint64_t sequence,Bytes candidate){
  if(!settle(sequence))return false;
  candidate_=std::move(candidate);
  return true;
 }

 bool generation_failed(std::uint64_t sequence){return settle(sequence);}
 void cancel_generation(){pending_=false;}
 void discard(){
  closed_=true;
  cancel_generation();
  last_.reset();
  candidate_.reset();
 }

private:
 Result<Attempt> start(Attempt attempt){
  if(closed_||pending_)
   return Result<Attempt>::failure(sc_error("edit_busy","An edit request is unavailable while the session is busy or closed"));
  if(sequence_==UINT64_MAX)
   return Result<Attempt>::failure(sc_error("request_exhausted","Edit request identifiers exhausted"));
  attempt.sequence=++sequence_;
  last_=attempt;
  pending_=true;
  return Result<Attempt>::success(std::move(attempt));
 }
 bool settle(std::uint64_t sequence){
  if(!pending_||sequence!=sequence_)return false;
  pending_=false;
  return true;
 }

 OpenScreenAiEditor target_;
 Bytes effective_;
 std::optional<Bytes> base_;
 Scope scope_;
 std::optional<Bytes> candidate_;
 std::optional<Attempt> last_;
 std::uint64_t sequence_=0;
 bool pending_=false;
 bool closed_=false;
};

/** Request data for the Smoothieware generation service. The source and prompt must be approved by the host. */
Result<std::string> encode_screen_ai_request(std::string_view request_id, const OpenScreenAiEditor& origin,
    const ScreenAiEditSession::Attempt& attempt, std::size_t max_source_bytes, const Viewport& viewport);
/** Verify the echoed identity and extract one model-generated YAML document. */
Result<Bytes> decode_screen_ai_reply(const std::string& body, std::string_view request_id, std::size_t max_source_bytes);
Result<std::string> build_kilo_screen_edit_prompt(const OpenScreenAiEditor& origin,
    const ScreenAiEditSession::Attempt& attempt, std::size_t max_source_bytes, const Viewport& viewport,
    const ComponentRegistry* registry = nullptr);
Result<std::string> encode_kilo_screen_edit(std::string_view prompt);
Result<Bytes> decode_kilo_screen_edit(const std::string& body, std::size_t max_source_bytes);

}
