#include <cmath>
#include <cstdio>
#include <map>
#include <stdexcept>
#include <string>

#include "lab3_servo_controller/servo_model.hpp"

using namespace lab3_servo_controller;

std::map<std::string, double> parseArguments(int argc, char ** argv) {
  std::map<std::string, double> parameters = {
    {"kp", 5.0},
    {"period", 0.05},
    {"max_acceleration", 0.5},
    {"actuation_delay", 0.0},
    {"feedback_delay", 0.0},
    {"compensation", 0.0},
    {"target", 0.05},
    {"duration", 10.0},
  };

  for (int i = 1; i + 1 < argc; i += 2) {
    std::string name = argv[i];

    if (name.rfind("--", 0) != 0 || parameters.count(name.substr(2)) == 0) {
      throw std::invalid_argument("Unknown argument: " + name);
    }

    parameters[name.substr(2)] = std::stod(argv[i + 1]);
  }

  return parameters;
}

int main(int argc, char ** argv) {
  std::map<std::string, double> parameters;

  try {
    parameters = parseArguments(argc, argv);
  } catch (const std::exception& error) {
    std::fprintf(stderr, "%s\n", error.what());
    return 1;
  }

  double kp = parameters["kp"];
  double target = parameters["target"];
  double compensation = parameters["compensation"];

  ServoModel servo(
    parameters["max_acceleration"],
    parameters["actuation_delay"],
    parameters["feedback_delay"]
  );

  long stepsPerPeriod = std::lround(parameters["period"] / ServoModel::physicsStep);
  long totalSteps = std::lround(parameters["duration"] / ServoModel::physicsStep);
  double command = 0.0;

  std::printf("time,position,velocity,measured_position,measured_velocity,command\n");

  for (long step = 0; step <= totalSteps; step++) {
    ServoState measured = servo.measure();

    if (step % stepsPerPeriod == 0) {
      double predictedPosition = measured.position + measured.velocity * compensation;
      command = kp * (target - predictedPosition);
      servo.command(command);
    }

    const ServoState& state = servo.getState();
    std::printf(
      "%.3f,%.6f,%.6f,%.6f,%.6f,%.6f\n",
      servo.getTime(), state.position, state.velocity,
      measured.position, measured.velocity, command
    );

    servo.advance(ServoModel::physicsStep);
  }

  return 0;
}
