#pragma once

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/clients/cl_room/cl_room.hpp"

namespace lab3_maid_robot {
namespace cl_room {

struct EvBedClean : sc::event<EvBedClean> {};
struct EvBedStillDirty : sc::event<EvBedStillDirty> {};
struct EvCleaningAbandoned : sc::event<EvCleaningAbandoned> {};

class CbCleanBed : public smacc2::SmaccClientBehavior {
private:
  ClRoom* room = nullptr;

public:
  void runtimeConfigure() override {
    this->requiresClient(room);
  }

  void onEntry() override {
    if (!room->doesHaveStains()) {
      RCLCPP_INFO(getLogger(), "Bed is clean.");

      this->postEvent<EvBedClean>();

      return;
    }

    bool isClean = room->cleanBedAttempt();
    int attempt = room->getCleanAttempts();

    if (isClean) {
      RCLCPP_INFO(
        getLogger(),
        "Cleaning attempt %d/%d: stains removed.",
        attempt,
        ClRoom::maxCleanAttempts
      );

      this->postEvent<EvBedClean>();
    } else if (room->hasExhaustedCleanAttempts()) {
      RCLCPP_WARN(
        getLogger(),
        "Cleaning attempt %d/%d: still stained, giving up.",
        attempt,
        ClRoom::maxCleanAttempts
      );

      this->postEvent<EvCleaningAbandoned>();
    } else {
      RCLCPP_INFO(
        getLogger(),
        "Cleaning attempt %d/%d: still stained, retrying.",
        attempt,
        ClRoom::maxCleanAttempts
      );

      this->postEvent<EvBedStillDirty>();
    }
  }
};

}  // namespace cl_room
}  // namespace lab3_maid_robot
