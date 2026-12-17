#pragma once

#include <string>

#include <gmock/gmock.h>

#include "lab4/hardware_logger.hpp"

namespace lab4
{

class MockHardwareLogger : public HardwareLogger {
public:
  MOCK_METHOD(void, logCriticalFault, (const std::string& reason, float voltage), (override));
  MOCK_METHOD(void, setStatusLed, (int colorCode), (override));
};

}  // namespace lab4
