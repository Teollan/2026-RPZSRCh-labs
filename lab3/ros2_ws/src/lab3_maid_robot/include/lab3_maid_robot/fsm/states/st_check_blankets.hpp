#pragma once

#include <chrono>
#include <thread>

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/sm_maid_robot.hpp"
#include "lab3_maid_robot/fsm/orthogonals/or_room.hpp"
#include "lab3_maid_robot/fsm/clients/cl_room/client_behaviors/cb_check_blankets.hpp"

namespace sm_maid_robot
{
using namespace smacc2::default_transition_tags;
using namespace lab3_maid_robot::cl_room;

struct StCheckBlankets : smacc2::SmaccState<StCheckBlankets, SmMaidRobot>
{
  using SmaccState::SmaccState;

  // TRANSITION TABLE
  typedef mpl::list<

    Transition<EvBlanketInSeason, StExitRoom, SUCCESS>,
    Transition<EvBlanketOutOfSeason, StChangeBlankets, ABORT>

    >reactions;

  // STATE FUNCTIONS
  static void staticConfigure() {
    configure_orthogonal<OrRoom, CbCheckBlankets>();
  }

  void onEntry() {
    RCLCPP_INFO(getLogger(), "Entered state ST_CHECK_BLANKETS.");
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }

  void onExit() {
    RCLCPP_INFO(getLogger(), "Exited state ST_CHECK_BLANKETS.");
  }
};
}  // namespace sm_maid_robot
