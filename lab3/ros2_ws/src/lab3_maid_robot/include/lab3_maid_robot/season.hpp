#pragma once

#include <cstdlib>
#include <string>

namespace lab3_maid_robot
{

enum class Season { Winter, Spring, Summer, Autumn };

inline std::string toString(Season season)
{
  switch (season) {
    case Season::Winter: return "winter";
    case Season::Spring: return "spring";
    case Season::Summer: return "summer";
    case Season::Autumn: return "autumn";
  }
  return "unknown";
}

inline Season makeRandomSeason() {
  return static_cast<Season>(std::rand() % 4);
}

// Winter -> Spring -> Summer -> Autumn -> Winter
inline Season nextSeason(Season season) {
  return static_cast<Season>((static_cast<int>(season) + 1) % 4);
}

}  // namespace lab3_maid_robot
