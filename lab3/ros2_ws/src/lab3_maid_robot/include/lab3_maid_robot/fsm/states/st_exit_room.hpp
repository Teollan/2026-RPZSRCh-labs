#pragma once

#include <chrono>
#include <thread>

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/sm_maid_robot.hpp"
#include "lab3_maid_robot/fsm/orthogonals/or_calendar.hpp"
#include "lab3_maid_robot/fsm/orthogonals/or_room.hpp"
#include "lab3_maid_robot/fsm/clients/cl_calendar/client_behaviors/cb_advance_season.hpp"
#include "lab3_maid_robot/fsm/clients/cl_room/client_behaviors/cb_exit_room.hpp"

namespace sm_maid_robot
{
using namespace smacc2::default_transition_tags;
using namespace lab3_maid_robot::cl_room;
using namespace lab3_maid_robot::cl_calendar;

struct StExitRoom : smacc2::SmaccState<StExitRoom, SmMaidRobot>
{
  using SmaccState::SmaccState;

  // TRANSITION TABLE
  typedef mpl::list<

    Transition<EvRoomExited, StEnterRoom, SUCCESS>

    >reactions;

  // STATE FUNCTIONS
  static void staticConfigure() {
    configure_orthogonal<OrRoom, CbExitRoom>();
    configure_orthogonal<OrCalendar, CbAdvanceSeason>();
  }

  void onEntry() {
    RCLCPP_INFO(getLogger(), "Entered state ST_EXIT_ROOM.");
    std::this_thread::sleep_for(std::chrono::seconds(1));
  }

  void onExit() {
    RCLCPP_INFO(getLogger(), "Exited state ST_EXIT_ROOM.");
  }
};
}  // namespace sm_maid_robot
