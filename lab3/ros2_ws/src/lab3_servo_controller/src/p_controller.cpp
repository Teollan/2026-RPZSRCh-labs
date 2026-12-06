#include <pluginlib/class_list_macros.hpp>

#include "lab3_servo_controller/servo_controller.hpp"

namespace lab3_servo_controller
{

class PController : public ServoController
{
protected:
  double computeCommand(double target, double position, double) const override {
    return kp * (target - position);
  }
};

}  // namespace lab3_servo_controller

PLUGINLIB_EXPORT_CLASS(lab3_servo_controller::PController, controller_interface::ControllerInterface)
