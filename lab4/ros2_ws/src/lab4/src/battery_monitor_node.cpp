#include "lab4/battery_monitor_node.hpp"

#include <rclcpp_components/register_node_macro.hpp>

#include "lab4/console_hardware_logger.hpp"

namespace lab4
{

BatteryMonitorNode::BatteryMonitorNode(const rclcpp::NodeOptions& options)
: BatteryMonitorNode(std::make_shared<ConsoleHardwareLogger>(), options) {}

BatteryMonitorNode::BatteryMonitorNode(
  std::shared_ptr<HardwareLogger> hardware,
  const rclcpp::NodeOptions& options)
: Node("battery_monitor", options), hardware(std::move(hardware)) {
  emergencyStopPublisher = create_publisher<EmergencyStop>("emergency_stop", 10);

  voltageSubscription = create_subscription<Voltage>(
    "battery_voltage", 10,
    [this](const Voltage& message) { onVoltage(message); }
  );

  resetFaultService = create_service<ResetFault>(
    "reset_fault",
    [this](
      const std::shared_ptr<ResetFault::Request> request,
      std::shared_ptr<ResetFault::Response> response) { onResetFault(*request, *response); }
  );

  watchdogTimer = create_wall_timer(watchdogPeriod, [this]() { onWatchdogTick(); });
}

bool BatteryMonitorNode::isHealthy(float voltage) const {
  return voltage >= underVoltageThreshold;
}

bool BatteryMonitorNode::hasFreshReading() const {
  return hasReading && ticksSinceReading < sensorTimeoutTicks;
}

void BatteryMonitorNode::publishEmergencyStop(bool isStopped) {
  EmergencyStop message;
  message.data = isStopped;
  emergencyStopPublisher->publish(message);
}

void BatteryMonitorNode::enterFault(const std::string& reason, float voltage) {
  if (isFaulted) {
    return;
  }

  isFaulted = true;
  hardware->logCriticalFault(reason, voltage);
  hardware->setStatusLed(LedColor::red);
  publishEmergencyStop(true);

  RCLCPP_ERROR(get_logger(), "%s (%.2f V): emergency stop", reason.c_str(), voltage);
}

void BatteryMonitorNode::onVoltage(const Voltage& message) {
  lastVoltage = message.data;
  hasReading = true;
  ticksSinceReading = 0;

  if (!isHealthy(lastVoltage)) {
    enterFault("UNDER_VOLTAGE", lastVoltage);
  } else if (!isFaulted) {
    hardware->setStatusLed(LedColor::green);
  }
}

void BatteryMonitorNode::onWatchdogTick() {
  ++ticksSinceReading;

  if (ticksSinceReading >= sensorTimeoutTicks) {
    enterFault("SENSOR_TIMEOUT", 0.0f);
  }
}

void BatteryMonitorNode::onResetFault(
  const ResetFault::Request&, ResetFault::Response& response)
{
  if (!isFaulted) {
    response.success = true;
    response.message = "no active fault";
    return;
  }

  if (!hasFreshReading() || !isHealthy(lastVoltage)) {
    response.success = false;
    response.message = "battery voltage is not healthy, fault kept";
    return;
  }

  isFaulted = false;
  hardware->setStatusLed(LedColor::green);
  publishEmergencyStop(false);

  response.success = true;
  response.message = "fault cleared";
  RCLCPP_INFO(get_logger(), "Fault cleared at %.2f V", lastVoltage);
}

}  // namespace lab4

RCLCPP_COMPONENTS_REGISTER_NODE(lab4::BatteryMonitorNode)
