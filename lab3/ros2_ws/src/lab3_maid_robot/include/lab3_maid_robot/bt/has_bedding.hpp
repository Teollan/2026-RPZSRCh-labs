#pragma once

#include <behaviortree_cpp/basic_types.h>
#include <rclcpp/rclcpp.hpp>

#include "lab3_maid_robot/bt/to_status.hpp"
#include "lab3_maid_robot/room.hpp"

namespace lab3_maid_robot {
namespace bt {

inline BT::NodeStatus hasBedding(const Room& room, const rclcpp::Logger& logger) {
  bool isPresent = room.doesHaveBedding();
  RCLCPP_INFO(logger, "Bedding is %s.", isPresent ? "present" : "missing");

  return toStatus(isPresent);
}

}  // namespace bt
}  // namespace lab3_maid_robot
