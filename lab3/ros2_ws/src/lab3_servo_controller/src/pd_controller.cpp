#include <pluginlib/class_list_macros.hpp>

#include "lab3_servo_controller/servo_controller.hpp"

namespace lab3_servo_controller
{

class PdController : public ServoController
{
private:
  double loopDelay = 0.0;

protected:
  double computeCommand(double target, double position, double velocity) const override {
    double predictedPosition = position + velocity * loopDelay;

    return kp * (target - predictedPosition);
  }

public:
  CallbackReturn on_init() override {
    auto_declare<double>("loop_delay", 0.15);

    return ServoController::on_init();
  }

  CallbackReturn on_configure(const rclcpp_lifecycle::State& previousState) override {
    loopDelay = get_node()->get_parameter("loop_delay").as_double();

    return ServoController::on_configure(previousState);
  }
};

}  // namespace lab3_servo_controller

PLUGINLIB_EXPORT_CLASS(lab3_servo_controller::PdController, controller_interface::ControllerInterface)
