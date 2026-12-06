#pragma once

#include <behaviortree_cpp/basic_types.h>
#include <rclcpp/rclcpp.hpp>

#include "lab3_maid_robot/room.hpp"

namespace lab3_maid_robot {
namespace bt {

inline BT::NodeStatus replaceBedding(Room& room, const rclcpp::Logger& logger) {
  room.replaceBedding();
  RCLCPP_INFO(logger, "Replaced pillows and sheets.");

  return BT::NodeStatus::SUCCESS;
}

}  // namespace bt
}  // namespace lab3_maid_robot
