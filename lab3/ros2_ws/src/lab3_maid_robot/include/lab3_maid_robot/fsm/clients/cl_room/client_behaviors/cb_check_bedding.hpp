#pragma once

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/clients/cl_room/cl_room.hpp"

namespace lab3_maid_robot {
namespace cl_room {

struct EvBeddingPresent : sc::event<EvBeddingPresent> {};
struct EvBeddingMissing : sc::event<EvBeddingMissing> {};

class CbCheckBedding : public smacc2::SmaccClientBehavior {
private:
  ClRoom* room = nullptr;

public:
  void runtimeConfigure() override {
    this->requiresClient(room);
  }

  void onEntry() override {
    if (room->doesHaveBedding()) {
      RCLCPP_INFO(getLogger(), "Bedding is present.");

      this->postEvent<EvBeddingPresent>();
    } else {
      RCLCPP_INFO(getLogger(), "Bedding is missing.");
      
      this->postEvent<EvBeddingMissing>();
    }
  }
};

}  // namespace cl_room
}  // namespace lab3_maid_robot
