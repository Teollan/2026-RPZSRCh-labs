#pragma once

#include <behaviortree_cpp/basic_types.h>
#include <rclcpp/rclcpp.hpp>

#include "lab3_maid_robot/bt/season_port.hpp"
#include "lab3_maid_robot/bt/to_status.hpp"
#include "lab3_maid_robot/room.hpp"

namespace lab3_maid_robot {
namespace bt {

inline BT::NodeStatus isBlanketInSeason(const Room& room, const BT::TreeNode& node, const rclcpp::Logger& logger) {
  Season currentSeason = getSeasonInput(node);
  bool isInSeason = room.isBlanketFor(currentSeason);
  RCLCPP_INFO(
    logger,
    "Blanket is for %s, current season is %s.",
    toString(room.getBlanketSeason()).c_str(),
    toString(currentSeason).c_str()
  );

  return toStatus(isInSeason);
}

}  // namespace bt
}  // namespace lab3_maid_robot
