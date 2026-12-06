#pragma once

#include <atomic>
#include <string>

#include <controller_interface/controller_interface.hpp>
#include <hardware_interface/types/hardware_interface_type_values.hpp>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64.hpp>

namespace lab3_servo_controller
{

using controller_interface::CallbackReturn;
using controller_interface::InterfaceConfiguration;
using controller_interface::interface_configuration_type;
using controller_interface::return_type;

class ServoController : public controller_interface::ControllerInterface
{
protected:
  std::string joint;
  double kp = 0.0;

private:
  std::atomic<double> target{0.0};
  rclcpp::Subscription<std_msgs::msg::Float64>::SharedPtr targetSubscription;

  hardware_interface::LoanedCommandInterface& velocityCommand() {
    return command_interfaces_[0];
  }

  const hardware_interface::LoanedStateInterface& positionState() const {
    return state_interfaces_[0];
  }

  const hardware_interface::LoanedStateInterface& velocityState() const {
    return state_interfaces_[1];
  }

protected:
  virtual double computeCommand(double target, double position, double velocity) const = 0;

public:
  CallbackReturn on_init() override {
    auto_declare<std::string>("joint", "servo_joint");
    auto_declare<double>("kp", 5.0);

    return CallbackReturn::SUCCESS;
  }

  InterfaceConfiguration command_interface_configuration() const override {
    return {
      interface_configuration_type::INDIVIDUAL,
      {joint + "/" + hardware_interface::HW_IF_VELOCITY}
    };
  }

  InterfaceConfiguration state_interface_configuration() const override {
    return {
      interface_configuration_type::INDIVIDUAL,
      {joint + "/" + hardware_interface::HW_IF_POSITION, joint + "/" + hardware_interface::HW_IF_VELOCITY}
    };
  }

  CallbackReturn on_configure(const rclcpp_lifecycle::State&) override {
    joint = get_node()->get_parameter("joint").as_string();
    kp = get_node()->get_parameter("kp").as_double();

    targetSubscription = get_node()->create_subscription<std_msgs::msg::Float64>(
      "/servo/target",
      rclcpp::QoS(1).transient_local(),
      [this](const std_msgs::msg::Float64& message) {
        target.store(message.data);
      }
    );

    return CallbackReturn::SUCCESS;
  }

  CallbackReturn on_deactivate(const rclcpp_lifecycle::State&) override {
    std::ignore = velocityCommand().set_value(0.0);

    return CallbackReturn::SUCCESS;
  }

  return_type update(const rclcpp::Time&, const rclcpp::Duration&) override {
    auto position = positionState().get_optional();
    auto velocity = velocityState().get_optional();

    if (!position || !velocity) {
      return return_type::OK;
    }

    double command = computeCommand(target.load(), *position, *velocity);
    std::ignore = velocityCommand().set_value(command);

    return return_type::OK;
  }
};

}  // namespace lab3_servo_controller
