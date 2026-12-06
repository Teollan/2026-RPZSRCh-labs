#pragma once

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/clients/cl_room/cl_room.hpp"

namespace lab3_maid_robot {
namespace cl_room {

struct EvRoomEntered : sc::event<EvRoomEntered> {};

class CbEnterRoom : public smacc2::SmaccClientBehavior {
private:
  ClRoom* room = nullptr;

public:
  void runtimeConfigure() override {
    this->requiresClient(room);
  }

  void onEntry() override {
    room->enterNewRoom();

    RCLCPP_INFO(
      getLogger(),
      "Entered room %d: bedding %s, bed %s, blanket for %s",
      room->getRoomNumber(),
      room->doesHaveBedding() ? "present" : "missing",
      room->doesHaveStains() ? "stained" : "clean",
      toString(room->getBlanketSeason()).c_str()
    );

    this->postEvent<EvRoomEntered>();
  }
};

}  // namespace cl_room
}  // namespace lab3_maid_robot
