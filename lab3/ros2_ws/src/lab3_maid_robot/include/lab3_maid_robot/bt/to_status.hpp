#pragma once

#include <behaviortree_cpp/basic_types.h>

namespace lab3_maid_robot {
namespace bt {

inline BT::NodeStatus toStatus(bool isSuccess) {
  return isSuccess ? BT::NodeStatus::SUCCESS : BT::NodeStatus::FAILURE;
}

}  // namespace bt
}  // namespace lab3_maid_robot
