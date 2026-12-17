#include <memory>
#include <vector>

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <rtest/publisher_mock.hpp>
#include <rtest/service_mock.hpp>
#include <rtest/subscription_mock.hpp>
#include <rtest/create_timer_mock.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_msgs/msg/float32.hpp>
#include <std_srvs/srv/trigger.hpp>

#include "lab4/battery_monitor_node.hpp"
#include "mock_hardware_logger.hpp"

using ::testing::_;
using ::testing::Field;
using ::testing::FloatEq;
using ::testing::Mock;
using ::testing::SaveArg;
using ::testing::StrictMock;

using lab4::BatteryMonitorNode;
using lab4::LedColor;
using lab4::MockHardwareLogger;
using EmergencyStop = std_msgs::msg::Bool;
using ResetFault = std_srvs::srv::Trigger;
using Voltage = std_msgs::msg::Float32;

class BatteryMonitorNodeTest : public ::testing::Test {
protected:
  std::shared_ptr<StrictMock<MockHardwareLogger>> hardware;
  std::shared_ptr<BatteryMonitorNode> node;
  std::shared_ptr<rclcpp::Subscription<Voltage>> voltageSubscription;
  std::shared_ptr<rtest::PublisherMock<EmergencyStop>> emergencyStop;
  std::shared_ptr<rtest::ServiceMock<ResetFault>> resetFault;
  std::shared_ptr<rclcpp::TimerBase> watchdog;

  void SetUp() override {
    rclcpp::init(0, nullptr);

    hardware = std::make_shared<StrictMock<MockHardwareLogger>>();
    node = std::make_shared<BatteryMonitorNode>(hardware);

    voltageSubscription = rtest::findSubscription<Voltage>(node, "/battery_voltage");
    ASSERT_TRUE(voltageSubscription);

    emergencyStop = rtest::findPublisher<EmergencyStop>(node, "/emergency_stop");
    ASSERT_TRUE(emergencyStop);

    resetFault = rtest::findService<ResetFault>(node, "/reset_fault");
    ASSERT_TRUE(resetFault);

    std::vector<std::shared_ptr<rclcpp::TimerBase>> timers = rtest::findTimers(node);
    ASSERT_EQ(timers.size(), 1u);
    watchdog = timers[0];
  }

  void TearDown() override {
    watchdog.reset();
    resetFault.reset();
    emergencyStop.reset();
    voltageSubscription.reset();
    node.reset();
    hardware.reset();

    rclcpp::shutdown();
  }

  void sendVoltage(float voltage) {
    voltageSubscription->handle_message(voltage);
  }

  void tickWatchdog(int count) {
    for (int i = 0; i < count; ++i) {
      std::shared_ptr<void> callInfo = watchdog->call();
      ASSERT_TRUE(callInfo) << "watchdog timer is cancelled";
      watchdog->execute_callback(callInfo);
    }
  }

  ResetFault::Response callResetFault() {
    ResetFault::Response response;
    EXPECT_CALL(*resetFault, send_response(_, _)).WillOnce(SaveArg<1>(&response));

    resetFault->handle_request(
      std::make_shared<rmw_request_id_t>(),
      std::make_shared<ResetFault::Request>()
    );

    return response;
  }

  void enterUnderVoltageFault() {
    EXPECT_CALL(*hardware, logCriticalFault("UNDER_VOLTAGE", FloatEq(9.8f)));
    EXPECT_CALL(*hardware, setStatusLed(LedColor::red));
    EXPECT_CALL(*emergencyStop, publish(Field(&EmergencyStop::data, true)));

    sendVoltage(9.8f);

    Mock::VerifyAndClearExpectations(hardware.get());
    Mock::VerifyAndClearExpectations(emergencyStop.get());
  }
};

TEST_F(BatteryMonitorNodeTest, NominalVoltageTurnsLedGreen) {
  EXPECT_CALL(*hardware, setStatusLed(LedColor::green));
  EXPECT_CALL(*emergencyStop, publish(Field(&EmergencyStop::data, true))).Times(0);

  sendVoltage(12.4f);
}

TEST_F(BatteryMonitorNodeTest, UnderVoltageTriggersEmergencyStop) {
  EXPECT_CALL(*hardware, logCriticalFault("UNDER_VOLTAGE", FloatEq(9.8f))).Times(1);
  EXPECT_CALL(*hardware, setStatusLed(LedColor::red));
  EXPECT_CALL(*emergencyStop, publish(Field(&EmergencyStop::data, true))).Times(1);

  sendVoltage(9.8f);
}

TEST_F(BatteryMonitorNodeTest, UnderVoltageFaultIsLatched) {
  enterUnderVoltageFault();

  EXPECT_CALL(*emergencyStop, publish(_)).Times(0);

  sendVoltage(9.5f);
  sendVoltage(12.4f);
}

TEST_F(BatteryMonitorNodeTest, WatchdogDetectsMissingSensor) {
  EXPECT_CALL(*emergencyStop, publish(_)).Times(0);
  tickWatchdog(BatteryMonitorNode::sensorTimeoutTicks - 1);
  Mock::VerifyAndClearExpectations(emergencyStop.get());

  EXPECT_CALL(*hardware, logCriticalFault("SENSOR_TIMEOUT", FloatEq(0.0f))).Times(1);
  EXPECT_CALL(*hardware, setStatusLed(LedColor::red));
  EXPECT_CALL(*emergencyStop, publish(Field(&EmergencyStop::data, true))).Times(1);

  tickWatchdog(1);
}

TEST_F(BatteryMonitorNodeTest, ReadingsKeepWatchdogQuiet) {
  EXPECT_CALL(*hardware, setStatusLed(LedColor::green)).Times(2);
  EXPECT_CALL(*emergencyStop, publish(_)).Times(0);

  for (int i = 0; i < 2; ++i) {
    tickWatchdog(BatteryMonitorNode::sensorTimeoutTicks - 1);
    sendVoltage(12.4f);
  }
}

TEST_F(BatteryMonitorNodeTest, ResetFaultClearsFaultOnHealthyVoltage) {
  enterUnderVoltageFault();

  sendVoltage(12.0f);

  EXPECT_CALL(*hardware, setStatusLed(LedColor::green));
  EXPECT_CALL(*emergencyStop, publish(Field(&EmergencyStop::data, false)));

  ResetFault::Response response = callResetFault();

  EXPECT_TRUE(response.success);
}

TEST_F(BatteryMonitorNodeTest, ResetFaultRefusedWhileVoltageLow) {
  enterUnderVoltageFault();

  EXPECT_CALL(*emergencyStop, publish(_)).Times(0);

  ResetFault::Response response = callResetFault();

  EXPECT_FALSE(response.success);
}
