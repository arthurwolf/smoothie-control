#pragma once
#include <smoothie_control/probe_touch.hpp>

namespace smoothie_control::probe {
// Only G54 through G59 can be targeted. The extended systems G59.1
// through G59.3 must also remain unchanged throughout the transaction.
using OffsetBank=std::array<Point,9>;
struct Identity {
 U32 session=0,epoch=0,configuration=0,tool=0,calibration=0,run=0;
 std::string machine;
 bool matches(const Identity&) const;
};
struct WorkObservation {
 Identity owner;
 std::uint64_t observed_at=0;
 unsigned active=0;
 bool absolute_mm=false,uncompensated=false,idle=false,authorized=false;
 std::optional<OffsetBank> bank;
 bool complete() const;
};
// Both arguments are complete, correlated v2 responses without the terminal ok.
// Identity, authority and idle state come from the service, never from $G.
bool read_work_frame(WorkObservation&,std::string_view modal,const std::vector<std::string>& verbose);
enum class WriteState {empty,review,awaiting_readback,verified,unchanged,conflict,discarded};
// A proposal is consumed on issuance. Never replay a command after delivery
// becomes uncertain. A subsequent read is the only way out of that state.
class WorkWrite {
 public:
 bool prepare(const WorkObservation&,unsigned system,const Measurement&,const Techniques&);
 Result<std::string> issue(const WorkObservation&);
 WriteState verify(const WorkObservation&);
 void discard();
 WriteState state() const{return state_;}
 const OffsetBank& expected() const{return expected_;}
 const std::optional<Point>& readback() const{return readback_;}
 private:
 WriteState state_=WriteState::empty;
 WorkObservation before_{};
 OffsetBank expected_{};
 std::optional<Point> readback_;
 unsigned slot_=0;
 std::array<bool,3> axes_{};
};
}
