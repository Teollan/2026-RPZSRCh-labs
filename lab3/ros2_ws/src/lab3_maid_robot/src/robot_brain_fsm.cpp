#include <cstdlib>
#include <ctime>

#include <lab3_maid_robot/fsm/sm_maid_robot.hpp>

int main(int argc, char ** argv)
{
  std::srand(std::time(nullptr));
  rclcpp::init(argc, argv);
  smacc2::run<sm_maid_robot::SmMaidRobot>();
}