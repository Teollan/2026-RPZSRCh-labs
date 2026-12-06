// Mission logic: only decides where the joint should be, never how to get there.
// Alternates the target between 0 and `target` every `hold_time` seconds, a repeating step.

#include <chrono>
#include <memory>

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64.hpp>

class RobotBrain : public rclcpp::Node
{
private:
  double stepTarget;
  bool isStepUp = false;

  rclcpp::Publisher<std_msgs::msg::Float64>::SharedPtr targetPublisher;
  rclcpp::TimerBase::SharedPtr timer;

  void toggleTarget() {
    isStepUp = !isStepUp;

    std_msgs::msg::Float64 message;
    message.data = isStepUp ? stepTarget : 0.0;
    targetPublisher->publish(message);

    RCLCPP_INFO(get_logger(), "New target: %.3f rad", message.data);
  }

public:
  RobotBrain()
  : Node("robot_brain")
  {
    stepTarget = declare_parameter("target", 0.05);
    double holdTime = declare_parameter("hold_time", 5.0);

    targetPublisher = create_publisher<std_msgs::msg::Float64>(
      "/servo/target", rclcpp::QoS(1).transient_local());
    timer = create_wall_timer(
      std::chrono::duration<double>(holdTime), [this]() {toggleTarget();});

    toggleTarget();
  }
};

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<RobotBrain>());
  rclcpp::shutdown();

  return 0;
}
