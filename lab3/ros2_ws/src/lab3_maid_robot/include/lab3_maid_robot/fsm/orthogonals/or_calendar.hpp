#pragma once

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/clients/cl_calendar/cl_calendar.hpp"

namespace sm_maid_robot
{
class OrCalendar : public smacc2::Orthogonal<OrCalendar>
{
public:
  void onInitialize() override {
    this->createClient<lab3_maid_robot::cl_calendar::ClCalendar>();
  }
};
}  // namespace sm_maid_robot
