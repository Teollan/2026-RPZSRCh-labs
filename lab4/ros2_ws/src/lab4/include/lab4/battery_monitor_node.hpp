#pragma once

#include <chrono>
#include <memory>
#include <string>

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_msgs/msg/float32.hpp>
#include <std_srvs/srv/trigger.hpp>

#include "lab4/hardware_logger.hpp"

namespace lab4
{

class BatteryMonitorNode : public rclcpp::Node
{
public:
  static constexpr float underVoltageThreshold = 10.5f;
  static constexpr std::chrono::seconds watchdogPeriod{1};
  static constexpr int sensorTimeoutTicks = 3;

private:
  using Voltage = std_msgs::msg::Float32;
  using EmergencyStop = std_msgs::msg::Bool;
  using ResetFault = std_srvs::srv::Trigger;

  std::shared_ptr<HardwareLogger> hardware;

  float lastVoltage = 0.0f;
  bool hasReading = false;
  int ticksSinceReading = 0;
  bool isFaulted = false;

  rclcpp::Subscription<Voltage>::SharedPtr voltageSubscription;
  rclcpp::Publisher<EmergencyStop>::SharedPtr emergencyStopPublisher;
  rclcpp::Service<ResetFault>::SharedPtr resetFaultService;
  rclcpp::TimerBase::SharedPtr watchdogTimer;

  bool isHealthy(float voltage) const;
  bool hasFreshReading() const;
  void publishEmergencyStop(bool isStopped);
  void enterFault(const std::string& reason, float voltage);

  void onVoltage(const Voltage& message);
  void onWatchdogTick();
  void onResetFault(const ResetFault::Request& request, ResetFault::Response& response);

public:
  explicit BatteryMonitorNode(const rclcpp::NodeOptions& options = rclcpp::NodeOptions());

  explicit BatteryMonitorNode(
    std::shared_ptr<HardwareLogger> hardware,
    const rclcpp::NodeOptions& options = rclcpp::NodeOptions());
};

}  // namespace lab4
