#pragma once

#include <smacc2/smacc.hpp>

#include "lab3_maid_robot/fsm/clients/cl_calendar/cl_calendar.hpp"

namespace lab3_maid_robot {
namespace cl_calendar {

// Moves the calendar to the next season. Posts no event: no transition
// depends on it, it runs next to the room behavior of the same state.
class CbAdvanceSeason : public smacc2::SmaccClientBehavior {
private:
  ClCalendar* calendar = nullptr;

public:
  void runtimeConfigure() override {
    this->requiresClient(calendar);
  }

  void onEntry() override {
    calendar->advanceSeason();

    RCLCPP_INFO(getLogger(), "Season changed to %s.", toString(calendar->getCurrentSeason()).c_str());
  }
};

}  // namespace cl_calendar
}  // namespace lab3_maid_robot
