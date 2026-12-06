#pragma once

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/clients/cl_calendar/cl_calendar.hpp"
#include "lab3_maid_robot/fsm/clients/cl_room/cl_room.hpp"

namespace lab3_maid_robot {
namespace cl_room {

struct EvBlanketsChanged : sc::event<EvBlanketsChanged> {};

class CbChangeBlankets : public smacc2::SmaccClientBehavior {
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
    room->changeBlankets(currentSeason);

    RCLCPP_INFO(
      getLogger(),
      "Changed blankets to %s ones.",
      toString(currentSeason).c_str()
    );

    this->postEvent<EvBlanketsChanged>();
  }
};

}  // namespace cl_room
}  // namespace lab3_maid_robot
