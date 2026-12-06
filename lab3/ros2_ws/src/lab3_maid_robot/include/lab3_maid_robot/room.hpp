#pragma once

#include <cstdlib>

#include "lab3_maid_robot/season.hpp"

namespace lab3_maid_robot
{

class Room
{
private:
  int number = 0;
  bool hasBedding = true;
  bool hasStains = false;
  Season blanketSeason = Season::Winter;

public:
  Room() = default;

  Room(int number, bool hasBedding, bool hasStains, Season blanketSeason)
  : number(number),
    hasBedding(hasBedding),
    hasStains(hasStains),
    blanketSeason(blanketSeason)
  {}

  int getNumber() const {
    return number;
  }

  bool doesHaveBedding() const {
    return hasBedding;
  }

  void replaceBedding() {
    hasBedding = true;
  }

  bool doesHaveStains() const {
    return hasStains;
  }

  void removeStains() {
    hasStains = false;
  }

  Season getBlanketSeason() const {
    return blanketSeason;
  }

  bool isBlanketFor(Season season) const {
    return blanketSeason == season;
  }

  void changeBlankets(Season season) {
    blanketSeason = season;
  }
};

inline bool randomChance(double probability) {
  return std::rand() < probability * RAND_MAX;
}

inline Room makeRandomizedRoom(int number, double beddingMissingProbability = 0.5, double stainProbability = 0.5) {
  return Room(
    number,
    !randomChance(beddingMissingProbability),
    randomChance(stainProbability),
    makeRandomSeason()
  );
}

inline bool attemptStainRemoval(Room& room, double successProbability = 0.4) {
  if (room.doesHaveStains() && randomChance(successProbability)) {
    room.removeStains();
  }

  return !room.doesHaveStains();
}

}  // namespace lab3_maid_robot
