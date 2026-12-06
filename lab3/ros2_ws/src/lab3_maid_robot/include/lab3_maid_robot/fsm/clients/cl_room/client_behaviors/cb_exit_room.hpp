#pragma once

#include <smacc2/smacc.hpp>

namespace lab3_maid_robot {
namespace cl_room {

struct EvRoomExited : sc::event<EvRoomExited> {};

class CbExitRoom : public smacc2::SmaccClientBehavior {
public:
  void onEntry() override {
    RCLCPP_INFO(getLogger(), "Exited room.");

    this->postEvent<EvRoomExited>();
  }
};

}  // namespace cl_room
}  // namespace lab3_maid_robot
