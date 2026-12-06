#pragma once

#include <behaviortree_cpp/basic_types.h>
#include <rclcpp/rclcpp.hpp>

#include "lab3_maid_robot/bt/to_status.hpp"
#include "lab3_maid_robot/room.hpp"

namespace lab3_maid_robot {
namespace bt {

inline BT::NodeStatus hasStains(const Room& room, const rclcpp::Logger& logger) {
  bool isStained = room.doesHaveStains();
  RCLCPP_INFO(logger, "Bed is %s.", isStained ? "stained" : "clean");

  return toStatus(isStained);
}

}  // namespace bt
}  // namespace lab3_maid_robot
