#pragma once

#include <string>

#include <rclcpp/rclcpp.hpp>

#include "lab4/hardware_logger.hpp"

namespace lab4
{

class ConsoleHardwareLogger : public lab4::HardwareLogger
{
private:
  rclcpp::Logger logger = rclcpp::get_logger("hardware");

public:
  void logCriticalFault(const std::string& reason, float voltage) override {
    RCLCPP_FATAL(logger, "Black box: %s at %.2f V", reason.c_str(), voltage);
  }

  void setStatusLed(int colorCode) override {
    RCLCPP_INFO(logger, "Status LED: %d", colorCode);
  }
};

} // namespace lab4
