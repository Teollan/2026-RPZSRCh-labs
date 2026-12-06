#pragma once

#include <behaviortree_cpp/basic_types.h>
#include <rclcpp/rclcpp.hpp>

#include "lab3_maid_robot/room.hpp"

namespace lab3_maid_robot {
namespace bt {

inline BT::NodeStatus enterRoom(Room& room, const rclcpp::Logger& logger) {
  room = makeRandomizedRoom(room.getNumber() + 1);
  RCLCPP_INFO(
    logger,
    "Entered room %d: bedding %s, bed %s, blanket for %s",
    room.getNumber(),
    room.doesHaveBedding() ? "present" : "missing",
    room.doesHaveStains() ? "stained" : "clean",
    toString(room.getBlanketSeason()).c_str()
  );

  return BT::NodeStatus::SUCCESS;
}

}  // namespace bt
}  // namespace lab3_maid_robot
