#pragma once

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/clients/cl_room/cl_room.hpp"

namespace sm_maid_robot
{
class OrRoom : public smacc2::Orthogonal<OrRoom>
{
public:
  void onInitialize() override {
    this->createClient<lab3_maid_robot::cl_room::ClRoom>();
  }
};
}  // namespace sm_maid_robot
