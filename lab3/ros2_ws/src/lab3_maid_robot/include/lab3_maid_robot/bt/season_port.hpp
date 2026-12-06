#pragma once

#include <behaviortree_cpp/tree_node.h>

#include "lab3_maid_robot/season.hpp"

namespace lab3_maid_robot {
namespace bt {

inline Season getSeasonInput(const BT::TreeNode& node) {
  auto season = node.getInput<Season>("season");

  if (!season) {
    throw BT::RuntimeError("Missing port [season]: ", season.error());
  }

  return season.value();
}

}  // namespace bt
}  // namespace lab3_maid_robot
