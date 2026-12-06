#pragma once

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/clients/cl_room/cl_room.hpp"

namespace lab3_maid_robot {
namespace cl_room {

struct EvBeddingReplaced : sc::event<EvBeddingReplaced> {};

class CbReplaceBedding : public smacc2::SmaccClientBehavior {
private:
  ClRoom* room = nullptr;

public:
  void runtimeConfigure() override {
    this->requiresClient(room);
  }

  void onEntry() override {
    room->replaceBedding();

    RCLCPP_INFO(getLogger(), "Replaced pillows and sheets.");

    this->postEvent<EvBeddingReplaced>();
  }
};

}  // namespace cl_room
}  // namespace lab3_maid_robot
