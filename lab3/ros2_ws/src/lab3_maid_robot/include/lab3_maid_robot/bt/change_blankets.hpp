#pragma once

#include <behaviortree_cpp/basic_types.h>
#include <rclcpp/rclcpp.hpp>

#include "lab3_maid_robot/bt/season_port.hpp"
#include "lab3_maid_robot/room.hpp"

namespace lab3_maid_robot {
namespace bt {

inline BT::NodeStatus changeBlankets(Room& room, const BT::TreeNode& node, const rclcpp::Logger& logger) {
  Season currentSeason = getSeasonInput(node);
  room.changeBlankets(currentSeason);
  RCLCPP_INFO(logger, "Changed blankets to %s ones.", toString(currentSeason).c_str());

  return BT::NodeStatus::SUCCESS;
}

}  // namespace bt
}  // namespace lab3_maid_robot
