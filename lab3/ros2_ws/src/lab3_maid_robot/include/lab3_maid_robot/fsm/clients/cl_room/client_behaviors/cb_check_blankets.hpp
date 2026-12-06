#pragma once

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/clients/cl_calendar/cl_calendar.hpp"
#include "lab3_maid_robot/fsm/clients/cl_room/cl_room.hpp"

namespace lab3_maid_robot {
namespace cl_room {

struct EvBlanketInSeason : sc::event<EvBlanketInSeason> {};
struct EvBlanketOutOfSeason : sc::event<EvBlanketOutOfSeason> {};

class CbCheckBlankets : public smacc2::SmaccClientBehavior {
private:
  ClRoom* room = nullptr;
  cl_calendar::ClCalendar* calendar = nullptr;

public:
  void runtimeConfigure() override {
    this->requiresClient(room);
    // Lives in OrCalendar: SMACC2 finds it in the other orthogonal (with a warning).
    this->requiresClient(calendar);
  }

  void onEntry() override {
    Season currentSeason = calendar->getCurrentSeason();

    if (room->isBlanketFor(currentSeason)) {
      RCLCPP_INFO(
        getLogger(),
        "Blanket is for %s, matches the season.",
        toString(room->getBlanketSeason()).c_str()
      );

      this->postEvent<EvBlanketInSeason>();
    } else {
      RCLCPP_INFO(
        getLogger(),
        "Blanket is for %s, but it is %s.",
        toString(room->getBlanketSeason()).c_str(),
        toString(currentSeason).c_str()
      );
      
      this->postEvent<EvBlanketOutOfSeason>();
    }
  }
};

}  // namespace cl_room
}  // namespace lab3_maid_robot
