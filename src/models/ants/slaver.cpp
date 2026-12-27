#include "models/ants/slaver.hpp"

#include "config.hpp"
#include "models/ants/ant_role.hpp"
#include "models/cell.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"

Slaver::Slaver(int id,
               const Position& startPos,
               const Position& colonyCenter,
               int maxAgeHours)
    : Ant(id, AntRole::SLAVER, startPos, colonyCenter, maxAgeHours),
      stolenLarvae(0),
      returningToEnemyNest(false),
      escaped(false),
      entryCorner(startPos) {}

void Slaver::step(Grid& grid, Colony& colony) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    eat(grid, colony);
    if (!isAlive()) {
        return;
    }

    if (returningToEnemyNest) {
        moveHome(grid, false);
        if (pos == entryCorner) {
            escape();
        }
        return;
    }

    moveToward(grid, colonyCenter, false);
    if (pos == colonyCenter) {
        colony.notifyQueenAttacked();
        const int stolen = colony.getConfig().larvaeStolenPerAttack;
        captureLarvae(stolen);
        colony.recordLarvaeStolen(stolen);
    }
}

int Slaver::getStolenLarvae() const {
    return stolenLarvae;
}

bool Slaver::isReturning() const {
    return returningToEnemyNest;
}

bool Slaver::hasEscaped() const {
    return escaped;
}

void Slaver::captureLarvae(int count) {
    if (count <= 0) {
        return;
    }
    stolenLarvae += count;
    returningToEnemyNest = true;
}

void Slaver::escape() {
    // Sortie du terrain : la fourmi rejoint sa colonie, hors de la simulation.
    escaped = true;
    alive = false;
}

double Slaver::getDailyRation(const SimulationConfig& config) const {
    return config.slaverDailyFood;
}

int Slaver::getMaxHungerDays(const SimulationConfig& config) const {
    return config.slaverMaxHungerDays;
}

bool Slaver::takeRation(Grid& grid, Colony& colony, double ration) {
    if (!grid.isValidPosition(pos)) {
        return false;
    }
    Cell& cell = grid.getCell(pos);
    if (cell.getType() == CellType::COLONY) {
        return colony.consumeFood(ration);
    }
    if (cell.getType() == CellType::FOOD && cell.getFoodAmount() >= ration) {
        cell.takeFood(ration);
        return true;
    }
    return false;
}

bool Slaver::isHomeCell(const Grid&, const Position& p) const {
    return p == entryCorner;
}

Position Slaver::getHome() const {
    return entryCorner;
}
