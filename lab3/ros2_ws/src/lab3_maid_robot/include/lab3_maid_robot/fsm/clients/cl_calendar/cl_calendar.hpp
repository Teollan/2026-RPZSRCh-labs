#pragma once

#include <smacc2/smacc_client.hpp>

#include "lab3_maid_robot/season.hpp"

namespace lab3_maid_robot
{
namespace cl_calendar
{

class ClCalendar : public smacc2::ISmaccClient
{
private:
  Season currentSeason = makeRandomSeason();

public:
  Season getCurrentSeason() const {
    return currentSeason;
  }

  void advanceSeason() {
    currentSeason = nextSeason(currentSeason);
  }
};

}  // namespace cl_calendar
}  // namespace lab3_maid_robot
