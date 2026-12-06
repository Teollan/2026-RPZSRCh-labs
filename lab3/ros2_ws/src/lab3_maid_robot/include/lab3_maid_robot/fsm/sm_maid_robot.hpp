#pragma once

#include <smacc2/smacc.hpp>

// CLIENTS
#include "lab3_maid_robot/fsm/clients/cl_calendar/cl_calendar.hpp"
#include "lab3_maid_robot/fsm/clients/cl_room/cl_room.hpp"

// ORTHOGONALS
#include "lab3_maid_robot/fsm/orthogonals/or_calendar.hpp"
#include "lab3_maid_robot/fsm/orthogonals/or_room.hpp"

using namespace boost;
using namespace smacc2;

namespace sm_maid_robot
{
// STATE forward declarations
struct StEnterRoom;
struct StCheckBedding;
struct StReplaceBedding;
struct StCleanBed;
struct StCheckBlankets;
struct StChangeBlankets;
struct StExitRoom;

// STATE_MACHINE
struct SmMaidRobot : public smacc2::SmaccStateMachineBase<SmMaidRobot, StEnterRoom>
{
  using SmaccStateMachineBase::SmaccStateMachineBase;

  virtual void onInitialize() override {
    this->createOrthogonal<OrRoom>();
    this->createOrthogonal<OrCalendar>();
  }
};

}  // namespace sm_maid_robot

// STATES
#include "lab3_maid_robot/fsm/states/st_enter_room.hpp"
#include "lab3_maid_robot/fsm/states/st_check_bedding.hpp"
#include "lab3_maid_robot/fsm/states/st_replace_bedding.hpp"
#include "lab3_maid_robot/fsm/states/st_clean_bed.hpp"
#include "lab3_maid_robot/fsm/states/st_check_blankets.hpp"
#include "lab3_maid_robot/fsm/states/st_change_blankets.hpp"
#include "lab3_maid_robot/fsm/states/st_exit_room.hpp"
