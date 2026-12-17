#pragma once

#include <numbers>
#include <vector>

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>

namespace lab4
{

class LowPassFilterNode : public rclcpp::Node
{
public:
  static constexpr double Fc = 1.0; // cutoff
  static constexpr double Fs = 20.0; // sample

  static constexpr double dt = 1.0 / Fs;
  static constexpr double tau = 1.0 / (2.0 * std::numbers::pi * Fc);
  static constexpr double alpha = dt / (tau + dt);

private:
  using Signal = std_msgs::msg::Float64MultiArray;

  double state = 0.0;
  bool _isPrimed = false;

  rclcpp::Subscription<Signal>::SharedPtr rawSubscription;
  rclcpp::Publisher<Signal>::SharedPtr filteredPublisher;

  void onRawSignal(const Signal& message);

public:
  explicit LowPassFilterNode(const rclcpp::NodeOptions& options = rclcpp::NodeOptions());

  bool isPrimed() const;
  void reset();
  double step(double sample);
  std::vector<double> filter(const std::vector<double>& samples);
};

}  // namespace lab4
