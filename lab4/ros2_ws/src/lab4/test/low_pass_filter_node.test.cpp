#include <chrono>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <numbers>
#include <vector>

#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>

#include "lab4/low_pass_filter_node.hpp"

using namespace std::chrono_literals;

using lab4::LowPassFilterNode;
using Signal = std_msgs::msg::Float64MultiArray;

namespace
{

constexpr double alpha = LowPassFilterNode::alpha;
constexpr double Fs = LowPassFilterNode::Fs;
constexpr double dt = LowPassFilterNode::dt;
constexpr double NaN = std::numeric_limits<double>::quiet_NaN();

std::vector<double> sine(double frequency, int count) {
  std::vector<double> samples;
  
  for (int n = 0; n < count; ++n) {
    samples.push_back(std::sin(2.0 * std::numbers::pi * frequency * n / Fs));
  }

  return samples;
}

double peak(const std::vector<double>& signal, size_t from) {
  double peak = 0.0;

  for (size_t i = from; i < signal.size(); ++i) {
    peak = std::max(peak, std::abs(signal[i]));
  }

  return peak;
}

}  // namespace

TEST(LowPassFilterCoefficient, MatchesFirstOrderDiscretisation) {
  // alpha = dt / (tau + dt) is the same as w*dt / (1 + w*dt), w = 2*pi*fc.
  double omega = 2.0 * std::numbers::pi * LowPassFilterNode::Fc;

  EXPECT_NEAR(alpha, (omega * dt) / (1.0 + (omega * dt)), 1e-12);
}

TEST(LowPassFilterCoefficient, IsStrictlyBetweenZeroAndOne) {
  EXPECT_GT(alpha, 0.0);
  EXPECT_LT(alpha, 1.0);
}

class LowPassFilterNodeTest : public ::testing::Test {
protected:
  std::shared_ptr<LowPassFilterNode> filterNode;
  std::shared_ptr<rclcpp::Node> helperNode;
  rclcpp::Publisher<Signal>::SharedPtr rawPublisher;
  rclcpp::Subscription<Signal>::SharedPtr filteredSubscription;
  std::unique_ptr<rclcpp::executors::SingleThreadedExecutor> executor;
  std::vector<Signal> received;

  void SetUp() override {
    rclcpp::init(0, nullptr);

    filterNode = std::make_shared<LowPassFilterNode>();
    helperNode = std::make_shared<rclcpp::Node>("test_helper");

    rawPublisher = helperNode->create_publisher<Signal>("signal/raw", 10);
    filteredSubscription = helperNode->create_subscription<Signal>(
      "signal/filtered", 10,
      [this](const Signal& message) { received.push_back(message); }
    );

    executor = std::make_unique<rclcpp::executors::SingleThreadedExecutor>();
    executor->add_node(filterNode);
    executor->add_node(helperNode);

    ASSERT_TRUE(spin([this]() {
      return rawPublisher->get_subscription_count() > 0 &&
        filteredSubscription->get_publisher_count() > 0;
    })) << "helper node never discovered the filter node";
  }

  void TearDown() override {
    executor.reset();
    filteredSubscription.reset();
    rawPublisher.reset();
    helperNode.reset();
    filterNode.reset();

    rclcpp::shutdown();
  }

  bool spin(const std::function<bool()>& isDone, std::chrono::milliseconds timeout = 2s) {
    auto deadline = std::chrono::steady_clock::now() + timeout;

    while (!isDone()) {
      if (std::chrono::steady_clock::now() > deadline) {
        return false;
      }

      executor->spin_some(10ms);
    }

    return true;
  }

  void publish(const std::vector<double>& samples) {
    Signal message;
    message.data = samples;
    rawPublisher->publish(message);
  }
};

TEST_F(LowPassFilterNodeTest, FirstSamplePrimesState) {
  EXPECT_FALSE(filterNode->isPrimed());

  EXPECT_DOUBLE_EQ(filterNode->step(5.0), 5.0);
  EXPECT_TRUE(filterNode->isPrimed());
}

TEST_F(LowPassFilterNodeTest, ConstantSignalPassesUnchanged) {
  std::vector<double> output = filterNode->filter(std::vector<double>(50, 0.3));

  for (double value : output) {
    EXPECT_DOUBLE_EQ(value, 0.3);
  }
}

TEST_F(LowPassFilterNodeTest, StepResponseFollowsExponential) {
  std::vector<double> input(60, 1.0);
  input[0] = 0.0;

  std::vector<double> output = filterNode->filter(input);

  ASSERT_EQ(output.size(), input.size());

  for (size_t n = 1; n < output.size(); ++n) {
    EXPECT_NEAR(output[n], 1.0 - std::pow(1.0 - alpha, n), 1e-12) << "at sample " << n;
    EXPECT_GT(output[n], output[n - 1]);
    EXPECT_LT(output[n], 1.0);
  }
}

TEST_F(LowPassFilterNodeTest, PassesSlowSignal) {
  std::vector<double> output = filterNode->filter(sine(0.1, 600));

  EXPECT_GT(peak(output, 200), 0.95);
}

TEST_F(LowPassFilterNodeTest, AttenuatesFastOscillation) {
  std::vector<double> output = filterNode->filter(sine(5.0, 200));

  EXPECT_LT(peak(output, 100), 0.25);
}

TEST_F(LowPassFilterNodeTest, StateCarriesOverBetweenChunks) {
  std::vector<double> input = sine(3.0, 40);
  std::vector<double> whole = filterNode->filter(input);

  filterNode->reset();
  std::vector<double> head = filterNode->filter({input.begin(), input.begin() + 15});
  std::vector<double> tail = filterNode->filter({input.begin() + 15, input.end()});
  head.insert(head.end(), tail.begin(), tail.end());

  EXPECT_EQ(head, whole);
}

TEST_F(LowPassFilterNodeTest, ResetClearsState) {
  filterNode->filter({1.0, 2.0, 3.0});
  filterNode->reset();

  EXPECT_FALSE(filterNode->isPrimed());
  EXPECT_DOUBLE_EQ(filterNode->step(-4.0), -4.0);
}

TEST_F(LowPassFilterNodeTest, PublishesFilteredSignal) {
  publish({0.0, 1.0, 1.0, 1.0});
  ASSERT_TRUE(spin([this]() { return received.size() == 1; }));

  publish({1.0, 1.0});
  ASSERT_TRUE(spin([this]() { return received.size() == 2; }));

  std::vector<double> output = received[0].data;
  output.insert(output.end(), received[1].data.begin(), received[1].data.end());

  ASSERT_EQ(output.size(), 6u);
  for (size_t n = 0; n < output.size(); ++n) {
    EXPECT_NEAR(output[n], 1.0 - std::pow(1.0 - alpha, n), 1e-12) << "at sample " << n;
  }
}

class LowPassFilterDeathTest : public LowPassFilterNodeTest
{
protected:
  void SetUp() override {
    GTEST_FLAG_SET(death_test_style, "threadsafe");
    LowPassFilterNodeTest::SetUp();
  }
};

TEST_F(LowPassFilterDeathTest, EmptyArrayAborts) {
  EXPECT_DEATH(filterNode->filter({}), "empty sample array");
}

TEST_F(LowPassFilterDeathTest, NanInArrayAborts) {
  EXPECT_DEATH(filterNode->filter({1.0, NaN, 2.0}), "NaN sample");
}

TEST_F(LowPassFilterDeathTest, NanStepAborts) {
  EXPECT_DEATH(filterNode->step(NaN), "NaN sample");
}

TEST_F(LowPassFilterDeathTest, NodeAbortsOnEmptyMessage) {
  EXPECT_DEATH({
    publish({});
    spin([]() { return false; });
  }, "empty sample array");
}

TEST_F(LowPassFilterDeathTest, NodeAbortsOnNanMessage) {
  EXPECT_DEATH({
    publish({0.5, NaN});
    spin([]() { return false; });
  }, "NaN sample");
}
