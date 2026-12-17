#include "lab4/low_pass_filter_node.hpp"

#include <cassert>
#include <cmath>

#include <rclcpp_components/register_node_macro.hpp>

namespace lab4
{

LowPassFilterNode::LowPassFilterNode(const rclcpp::NodeOptions& options)
: Node("low_pass_filter", options) {
  filteredPublisher = create_publisher<Signal>("signal/filtered", 10);

  rawSubscription = create_subscription<Signal>(
    "signal/raw", 10,
    [this](const Signal& message) { onRawSignal(message); }
  );

  RCLCPP_INFO(
    get_logger(), "Low-pass filter: fc = %.2f Hz, fs = %.2f Hz, alpha = %.4f",
    Fc, Fs, alpha
  );
}

void LowPassFilterNode::onRawSignal(const Signal& message) {
  Signal filtered;
  filtered.data = filter(message.data);
  filteredPublisher->publish(filtered);
}

bool LowPassFilterNode::isPrimed() const {
  return _isPrimed;
}

void LowPassFilterNode::reset() {
  state = 0.0;
  _isPrimed = false;
}

double LowPassFilterNode::step(double sample) {
  assert(!std::isnan(sample) && "NaN sample");

  if (!_isPrimed) {
    state = sample;
    _isPrimed = true;
  } else {
    state += alpha * (sample - state);
  }

  return state;
}

std::vector<double> LowPassFilterNode::filter(const std::vector<double>& samples) {
  assert(!samples.empty() && "empty sample array");

  std::vector<double> output;
  output.reserve(samples.size());

  for (double sample : samples) {
    output.push_back(step(sample));
  }

  return output;
}

}  // namespace lab4

RCLCPP_COMPONENTS_REGISTER_NODE(lab4::LowPassFilterNode)
