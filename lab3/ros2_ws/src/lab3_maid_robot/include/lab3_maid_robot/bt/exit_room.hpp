#pragma once

#include <behaviortree_cpp/basic_types.h>
#include <rclcpp/rclcpp.hpp>

namespace lab3_maid_robot {
namespace bt {

inline BT::NodeStatus exitRoom(const rclcpp::Logger& logger) {
  RCLCPP_INFO(logger, "Exited room.");

  return BT::NodeStatus::SUCCESS;
}

}  // namespace bt
}  // namespace lab3_maid_robot
