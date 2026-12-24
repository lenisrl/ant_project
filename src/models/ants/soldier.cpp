#include "models/ants/soldier.hpp"

#include <vector>

#include "models/ants/ant_role.hpp"
#include "models/ants/slaver.hpp"
#include "models/cell.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"

Soldier::Soldier(int id,
                 const Position& startPos,
                 const Position& center,
                 int maxAgeHours,
                 int patrolIntervalHours)
    : Ant(id, AntRole::SOLDIER, startPos, center, maxAgeHours),
      patrolIntervalHours(patrolIntervalHours > 0 ? patrolIntervalHours : 100 * 24) {}

void Soldier::step(Grid& grid, Colony& colony) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    eat(grid, colony);
    if (!isAlive()) {
        return;
    }

    if (ageHours % patrolIntervalHours == 0) {
        returningToCenter = true;
    }

    if (chaseSlaver(grid, colony)) {
        return;
    }

    if (returningToCenter) {
        moveHome(grid, true);
        if (pos == colonyCenter) {
            returningToCenter = false;
        }
        return;
    }
    patrol(grid);
}

bool Soldier::isReturningToCenter() const {
    return returningToCenter;
}

bool Soldier::chaseSlaver(Grid& grid, const Colony& colony) {
    const Slaver* nearest = nullptr;
    for (const auto& slaver : colony.getIntruders()) {
        if (!slaver->isAlive()) {
            continue;
        }
        if (slaver->getPosition() == pos) {
            return true;
        }
        if (nearest == nullptr && distance(slaver->getPosition(), pos) == 1) {
            nearest = slaver.get();
        }
    }
    if (nearest == nullptr) {
        return false;
    }

    const Position& target = nearest->getPosition();
    if (!grid.isValidPosition(target) || !grid.getCell(target).isExplored()) {
        return false;
    }
    return moveTo(grid, target);
}

void Soldier::patrol(Grid& grid) {
    const std::vector<Position> candidates = walkableNeighbors(grid, true);
    if (!candidates.empty()) {
        moveTo(grid, pickRandom(candidates));
    }
}

void Soldier::fightSlaver(Slaver& enemy) {
    if (!isAlive() || !enemy.isAlive()) {
        return;
    }
    enemy.alive = false;
}

void Soldier::fightSlaver(Slaver& enemy, Colony& colony) {
    if (!isAlive() || !enemy.isAlive()) {
        return;
    }
    const int rescued = enemy.getStolenLarvae();
    enemy.alive = false;
    if (rescued > 0) {
        colony.rescueLarvae(rescued);
    }
}
