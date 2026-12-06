#pragma once

#include <smacc2/smacc_client.hpp>

#include "lab3_maid_robot/room.hpp"

namespace lab3_maid_robot
{
namespace cl_room
{

class ClRoom : public smacc2::ISmaccClient
{
public:
  static constexpr int maxCleanAttempts = 3;

private:
  const double beddingMissingProbability;
  const double cleanSuccessProbability;

  Room room;
  int cleanAttempts = 0;

public:
  ClRoom(double beddingMissingProbability = 0.5, double cleanSuccessProbability = 0.4)
  : beddingMissingProbability(beddingMissingProbability),
    cleanSuccessProbability(cleanSuccessProbability)
  {}

  void enterNewRoom() {
    room = makeRandomizedRoom(room.getNumber() + 1, beddingMissingProbability);
    cleanAttempts = 0;
  }

  int getRoomNumber() const {
    return room.getNumber();
  }

  bool doesHaveBedding() const {
    return room.doesHaveBedding();
  }

  void replaceBedding() {
    room.replaceBedding();
  }

  bool doesHaveStains() const {
    return room.doesHaveStains();
  }

  bool cleanBedAttempt() {
    cleanAttempts++;

    return attemptStainRemoval(room, cleanSuccessProbability);
  }

  int getCleanAttempts() const {
    return cleanAttempts;
  }

  bool hasExhaustedCleanAttempts() const {
    return cleanAttempts >= maxCleanAttempts;
  }

  Season getBlanketSeason() const {
    return room.getBlanketSeason();
  }

  bool isBlanketFor(Season season) const {
    return room.isBlanketFor(season);
  }

  void changeBlankets(Season season) {
    room.changeBlankets(season);
  }
};

}  // namespace cl_room
}  // namespace lab3_maid_robot
