#pragma once

#include <behaviortree_cpp/basic_types.h>
#include <rclcpp/rclcpp.hpp>

#include "lab3_maid_robot/bt/to_status.hpp"
#include "lab3_maid_robot/room.hpp"

namespace lab3_maid_robot {
namespace bt {

inline BT::NodeStatus cleanStains(Room& room, const rclcpp::Logger& logger) {
  bool isClean = attemptStainRemoval(room);
  RCLCPP_INFO(logger, "Cleaning attempt: %s.", isClean ? "stains removed" : "still stained");

  return toStatus(isClean);
}

}  // namespace bt
}  // namespace lab3_maid_robot
