#pragma once

#include <algorithm>

#include "lab3_servo_controller/delay_line.hpp"

namespace lab3_servo_controller
{

struct ServoState {
  double position = 0.0;
  double velocity = 0.0;
};

class ServoModel {
public:
  static constexpr double physicsStep = 0.001;

private:
  const double maxAcceleration;

  DelayLine<double> actuation;
  DelayLine<ServoState> feedback;

  ServoState state;
  double time = 0.0;

public:
  ServoModel(double maxAcceleration, double actuationDelay, double feedbackDelay)
  : maxAcceleration(maxAcceleration),
    actuation(actuationDelay, 0.0),
    feedback(feedbackDelay, ServoState{})
  {
    feedback.push(time, state);
  }

  void command(double velocity) {
    actuation.push(time, velocity);
  }

  ServoState measure() {
    return feedback.get(time);
  }

  const ServoState& getState() const {
    return state;
  }

  double getTime() const {
    return time;
  }

  void advance(double duration) {
    double end = time + duration;

    while (time < end - 1e-9) {
      double step = std::min(physicsStep, end - time);
      double commandedVelocity = actuation.get(time);
      double maxVelocityChange = maxAcceleration * step;

      state.velocity += std::clamp(
        commandedVelocity - state.velocity,
        -maxVelocityChange,
        maxVelocityChange
      );

      state.position += state.velocity * step;
      time += step;

      feedback.push(time, state);
    }
  }
};

}  // namespace lab3_servo_controller
