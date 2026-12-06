#pragma once

#include <deque>

namespace lab3_servo_controller
{

template <typename T>
class DelayLine
{
private:
  static constexpr double timeTolerance = 1e-9;

  struct Sample {
    double time;
    T value;
  };

  const double delay;
  const T initialValue;
  std::deque<Sample> samples;

  bool isDue(const Sample& sample, double cutoff) const {
    return sample.time <= cutoff + timeTolerance;
  }

public:
  DelayLine(double delay, T initialValue)
  : delay(delay), initialValue(initialValue)
  {}

  void push(double time, const T& value) {
    samples.push_back({time, value});
  }

  T get(double time) {
    double cutoff = time - delay;

    while (samples.size() >= 2 && isDue(samples[1], cutoff)) {
      samples.pop_front();
    }

    if (!samples.empty() && isDue(samples.front(), cutoff)) {
      return samples.front().value;
    }

    return initialValue;
  }
};

}  // namespace lab3_servo_controller
