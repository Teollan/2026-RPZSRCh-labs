#pragma once

#include <behaviortree_cpp/tree_node.h>
#include <rclcpp/rclcpp.hpp>

#include "lab3_maid_robot/bt/season_port.hpp"

namespace lab3_maid_robot {
namespace bt {

inline BT::NodeStatus advanceSeason(BT::TreeNode& node, const rclcpp::Logger& logger) {
  Season season = nextSeason(getSeasonInput(node));
  node.setOutput("season", season);
  RCLCPP_INFO(logger, "Season changed to %s.", toString(season).c_str());

  return BT::NodeStatus::SUCCESS;
}

}  // namespace bt
}  // namespace lab3_maid_robot
