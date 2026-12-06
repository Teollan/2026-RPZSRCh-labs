// Simulated servo posing as real hardware: ros2_control can't tell the difference.

#include <memory>
#include <string>

#include <hardware_interface/actuator_interface.hpp>
#include <hardware_interface/types/hardware_interface_type_values.hpp>
#include <pluginlib/class_list_macros.hpp>
#include <rclcpp/rclcpp.hpp>

#include "lab3_servo_controller/servo_model.hpp"

namespace lab3_servo_controller
{

using hardware_interface::CallbackReturn;
using hardware_interface::return_type;

class ServoActuator : public hardware_interface::ActuatorInterface
{
private:
  std::unique_ptr<ServoModel> servo;

  std::string positionState;
  std::string velocityState;
  std::string velocityCommand;

  double readParameter(const std::string& name, double fallback) const {
    auto found = info_.hardware_parameters.find(name);
    return found == info_.hardware_parameters.end() ? fallback : std::stod(found->second);
  }

public:
  CallbackReturn on_init(const hardware_interface::HardwareComponentInterfaceParams& params) override {
    if (ActuatorInterface::on_init(params) != CallbackReturn::SUCCESS) {
      return CallbackReturn::ERROR;
    }

    if (info_.joints.size() != 1) {
      RCLCPP_ERROR(get_logger(), "ServoActuator drives exactly one joint, got %zu.", info_.joints.size());
      return CallbackReturn::ERROR;
    }

    const std::string& joint = info_.joints.front().name;
    positionState = joint + "/" + hardware_interface::HW_IF_POSITION;
    velocityState = joint + "/" + hardware_interface::HW_IF_VELOCITY;
    velocityCommand = joint + "/" + hardware_interface::HW_IF_VELOCITY;

    double maxAcceleration = readParameter("max_acceleration", 0.5);
    double actuationDelay = readParameter("actuation_delay", 0.0);
    double feedbackDelay = readParameter("feedback_delay", 0.0);
    servo = std::make_unique<ServoModel>(maxAcceleration, actuationDelay, feedbackDelay);

    RCLCPP_INFO(
      get_logger(),
      "Servo: a_max = %.2f rad/s^2, actuation delay = %.0f ms, feedback delay = %.0f ms.",
      maxAcceleration, actuationDelay * 1000, feedbackDelay * 1000
    );

    return CallbackReturn::SUCCESS;
  }

  CallbackReturn on_configure(const rclcpp_lifecycle::State&) override {
    set_state(positionState, 0.0);
    set_state(velocityState, 0.0);
    set_command(velocityCommand, 0.0);

    return CallbackReturn::SUCCESS;
  }

  return_type read(const rclcpp::Time&, const rclcpp::Duration& period) override {
    servo->advance(period.seconds());

    ServoState measured = servo->measure();
    set_state(positionState, measured.position);
    set_state(velocityState, measured.velocity);

    return return_type::OK;
  }

  return_type write(const rclcpp::Time&, const rclcpp::Duration&) override {
    servo->command(get_command(velocityCommand));

    return return_type::OK;
  }
};

}  // namespace lab3_servo_controller

PLUGINLIB_EXPORT_CLASS(lab3_servo_controller::ServoActuator, hardware_interface::ActuatorInterface)
