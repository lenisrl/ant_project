#include "models/ants/queen.hpp"

#include <random>

#include "config.hpp"
#include "models/colony.hpp"

Queen::Queen(int id, const Position& center, int maxAgeHours)
    : Ant(id, AntRole::QUEEN, center, center, maxAgeHours) {}

void Queen::step(Grid& grid, Colony& colony) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    eat(grid, colony);
}

void Queen::notifyAttacked() {
    attackedToday = true;
}

void Queen::resetDailyCounters() {
    attackedToday = false;
}

bool Queen::isAttackedToday() const {
    return attackedToday;
}

AntRole Queen::chooseBirthRole(const SimulationConfig& config) {
    if (!firstBornDone) {
        firstBornDone = true;
        return AntRole::SCOUT;
    }

    std::uniform_real_distribution<double> dist(0.0, 1.0);
    const double r = dist(randomGenerator());
    if (r < config.workerBirthProbability) {
        return AntRole::WORKER;
    }
    if (r < config.workerBirthProbability + config.soldierBirthProbability) {
        return AntRole::SOLDIER;
    }
    return AntRole::SCOUT;
}

double Queen::getDailyRation(const SimulationConfig& config) const {
    return config.queenDailyFood;
}
