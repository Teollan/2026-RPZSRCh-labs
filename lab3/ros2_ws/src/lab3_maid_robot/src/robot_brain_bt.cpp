#include <chrono>
#include <cstdlib>
#include <ctime>
#include <string>

#include <ament_index_cpp/get_package_share_directory.hpp>
#include <behaviortree_cpp/bt_factory.h>
#include <rclcpp/rclcpp.hpp>

#include "lab3_maid_robot/bt/advance_season.hpp"
#include "lab3_maid_robot/bt/change_blankets.hpp"
#include "lab3_maid_robot/bt/clean_stains.hpp"
#include "lab3_maid_robot/bt/enter_room.hpp"
#include "lab3_maid_robot/bt/exit_room.hpp"
#include "lab3_maid_robot/bt/has_bedding.hpp"
#include "lab3_maid_robot/bt/has_stains.hpp"
#include "lab3_maid_robot/bt/is_blanket_in_season.hpp"
#include "lab3_maid_robot/bt/replace_bedding.hpp"
#include "lab3_maid_robot/room.hpp"

using namespace lab3_maid_robot;

int main(int argc, char ** argv)
{
  std::srand(std::time(nullptr));
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("robot_brain_bt");

  std::string treeFile = ament_index_cpp::get_package_share_directory("lab3_maid_robot") + "/behavior_tree.xml";

  Room room;
  rclcpp::Logger logger = node->get_logger();

  BT::BehaviorTreeFactory factory;

  factory.registerSimpleCondition("HasBedding", [&](BT::TreeNode&) { return bt::hasBedding(room, logger); });
  factory.registerSimpleCondition("HasStains", [&](BT::TreeNode&) { return bt::hasStains(room, logger); });
  factory.registerSimpleCondition(
    "IsBlanketInSeason",
    [&](BT::TreeNode& node) { return bt::isBlanketInSeason(room, node, logger); },
    {BT::InputPort<Season>("season")}
  );

  factory.registerSimpleAction("EnterRoom", [&](BT::TreeNode&) { return bt::enterRoom(room, logger); });
  factory.registerSimpleAction("ReplaceBedding", [&](BT::TreeNode&) { return bt::replaceBedding(room, logger); });
  factory.registerSimpleAction("CleanStains", [&](BT::TreeNode&) { return bt::cleanStains(room, logger); });
  factory.registerSimpleAction(
    "ChangeBlankets",
    [&](BT::TreeNode& node) { return bt::changeBlankets(room, node, logger); },
    {BT::InputPort<Season>("season")}
  );
  factory.registerSimpleAction("ExitRoom", [&](BT::TreeNode&) { return bt::exitRoom(logger); });
  factory.registerSimpleAction(
    "AdvanceSeason",
    [&](BT::TreeNode& node) { return bt::advanceSeason(node, logger); },
    {BT::BidirectionalPort<Season>("season")}
  );

  RCLCPP_INFO(node->get_logger(), "Loading behavior tree from %s", treeFile.c_str());
  BT::Tree tree = factory.createTreeFromFile(treeFile);

  Season firstSeason = makeRandomSeason();
  tree.rootBlackboard()->set("current_season", firstSeason);
  RCLCPP_INFO(logger, "Starting season: %s.", toString(firstSeason).c_str());

  BT::NodeStatus status = BT::NodeStatus::RUNNING;
  while (rclcpp::ok() && status == BT::NodeStatus::RUNNING) {
    status = tree.tickOnce();
    tree.sleep(std::chrono::milliseconds(10));
  }

  if (status == BT::NodeStatus::RUNNING) {
    tree.haltTree();
    RCLCPP_INFO(node->get_logger(), "Interrupted, behavior tree halted.");
  } else {
    RCLCPP_INFO(node->get_logger(), "Behavior tree finished with %s", BT::toStr(status).c_str());
  }

  rclcpp::shutdown();
  return 0;
}
