#pragma once

#include <string>

namespace lab4
{

struct LedColor {
  static constexpr int off = 0;
  static constexpr int green = 1;
  static constexpr int red = 2;
};

class HardwareLogger {
public:
  virtual ~HardwareLogger() = default;

  virtual void logCriticalFault(const std::string& reason, float voltage) = 0;
  virtual void setStatusLed(int colorCode) = 0;
};

}  // namespace lab4
