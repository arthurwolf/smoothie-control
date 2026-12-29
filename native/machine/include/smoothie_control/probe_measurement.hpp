#pragma once
#include <smoothie_control/contracts.hpp>
#include <smoothie_control/probe.hpp>
#include <optional>

namespace smoothie_control::probe {
// All positions in the same machine frame. direction points into the material.
// Only final accepted contacts enter this list, never intermediate top checks.
struct Reading {
 Point position{}, direction{};
 unsigned tool=0;
 std::optional<double> reference_length;
};
// Radius follows the ball centre. Add the calibrated ball radius to
// recover an internal wall, subtract it for an external wall.
struct Circle {Point centre;double radius;};
std::optional<Circle> bore_section(const std::vector<Reading>&,std::size_t first,double agreement);
struct Metric {
 std::string name;
 double value;
 bool degrees;
};
struct Measurement {
 std::array<std::optional<double>,3> origin{};
 std::vector<Metric> metrics;
 bool outside_limit=false;
 std::optional<double> length_loss;
};
// Pure calculation. Returning an origin never authorizes or schedules a write.
Result<Measurement> solve(Routine task,const Dimensions& dimensions,const std::vector<Reading>& readings);
}
