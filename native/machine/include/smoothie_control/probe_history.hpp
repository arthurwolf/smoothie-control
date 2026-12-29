#pragma once
#include <smoothie_control/probe_run.hpp>
#include <deque>
#include <memory>

namespace smoothie_control::probe {
// History always uses the homed machine frame, in millimetres. Neither an
// applied work offset nor the current work system reinterprets a saved point.
struct RecordKey {
 Identity owner;
 std::uint64_t timestamp=0;
 Routine routine=Routine::count;
 unsigned system=0;
};
// A transaction can change a write outcome, never the measured data.
struct Evidence {
 Measurement measurement;
 std::vector<Reading> contacts;
 std::vector<Point> samples;
 std::string details;
};
struct Record {
 RecordKey key;
 std::shared_ptr<const Evidence> evidence;
 WriteState outcome=WriteState::empty;
};
struct SavedPoint {
 RecordKey key;
 double x=0,y=0;
};
class History {
 public:
 bool save(const Run&,std::uint64_t timestamp);
 bool reconcile(const Run&);
 std::vector<ProbeRecord> reports() const;
 const std::deque<Record>& records() const{return records_;}
 const std::deque<SavedPoint>& points() const{return points_;}
 std::optional<double> distance(const Identity& current,unsigned first,unsigned second) const;
 private:
 std::deque<Record> records_;
 std::deque<SavedPoint> points_;
};
}
