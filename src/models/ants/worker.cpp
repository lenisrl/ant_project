#include "models/ants/worker.hpp"

#include <algorithm>
#include <random>
#include <vector>

#include "config.hpp"
#include "models/cell.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"

Worker::Worker(int id,
               const Position& startPos,
               const Position& center,
               int maxAgeHours,
               double reserve,
               int minorAgeHours)
    : Worker(id, AntRole::WORKER, startPos, center, maxAgeHours, reserve, minorAgeHours) {}

Worker::Worker(int id,
               AntRole role,
               const Position& startPos,
               const Position& center,
               int maxAgeHours,
               double reserve,
               int minorAgeHours)
    : Ant(id, role, startPos, center, maxAgeHours),
      carriedFood(0.0),
      pheromoneReserve(reserve),
      initialReserve(reserve > 0.0 ? reserve : 500.0),
      lastDirection{0, 0},
      minorAgeHours(minorAgeHours) {}

void Worker::step(Grid& grid, Colony& colony) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    eat(grid, colony);
    if (!isAlive()) {
        dropFoodIfCarrying(grid);
        return;
    }

    if (isMinor()) {
        wanderInNest(grid);
        return;
    }

    if (isCarryingFood()) {
        stepReturning(grid, colony);
    } else {
        stepSearching(grid, colony);
    }
}

void Worker::wanderInNest(Grid& grid) {
    if (!isHomeCell(grid, pos)) {
        moveHome(grid, true);
        return;
    }

    std::vector<Position> nestCells{pos};
    for (const Position& candidate : walkableNeighbors(grid, false)) {
        if (isHomeCell(grid, candidate)) {
            nestCells.push_back(candidate);
        }
    }
    moveTo(grid, pickRandom(nestCells));
}

void Worker::stepSearching(Grid& grid, Colony& colony) {
    const SimulationConfig& config = colony.getConfig();
    if (isHomeCell(grid, pos)) {
        visitedThisTrip.clear();
    }
    if (pickUpFood(grid, config)) {
        return;
    }
    visitedThisTrip.insert(pos);

    std::vector<Position> fresh;
    for (const Position& candidate : walkableNeighbors(grid, true)) {
        if (visitedThisTrip.count(candidate) == 0) {
            fresh.push_back(candidate);
        }
    }

    // Impasse : revenir d'un pas sur le chemin mémorisé pour explorer une autre branche.
    if (fresh.empty()) {
        moveHome(grid, true);
        lastDirection = Position{0, 0};
        return;
    }

    const Position previous = pos;
    const Position chosen = chooseSearchStep(grid, fresh, config);
    if (moveTo(grid, chosen)) {
        lastDirection = Position{chosen.getX() - previous.getX(), chosen.getY() - previous.getY()};
        visitedThisTrip.insert(chosen);
        pickUpFood(grid, config);
    }
}

Position Worker::chooseSearchStep(const Grid& grid,
                                  const std::vector<Position>& pool,
                                  const SimulationConfig& config) const {
    for (const Position& candidate : pool) {
        const Cell& cell = grid.getCell(candidate);
        if (cell.getType() == CellType::FOOD && cell.getFoodAmount() > 0.0) {
            return candidate;
        }
    }

    std::uniform_real_distribution<double> chance(0.0, 1.0);
    if (chance(randomGenerator()) >= config.workerExplorationRate) {
        // Le dépôt décroît vers le nid : remonter le gradient mène à la nourriture.
        double bestPheromone = grid.isValidPosition(pos) ? grid.getCell(pos).getPheromoneLevel() : 0.0;
        std::vector<Position> bestCells;
        for (const Position& candidate : pool) {
            const double pheromone = grid.getCell(candidate).getPheromoneLevel();
            if (pheromone > bestPheromone) {
                bestPheromone = pheromone;
                bestCells.assign(1, candidate);
            } else if (!bestCells.empty() && pheromone == bestPheromone) {
                bestCells.push_back(candidate);
            }
        }
        if (!bestCells.empty()) {
            return pickRandom(bestCells);
        }
    }

    // Piste absente ou épuisée : poursuivre tout droit en s'éloignant de la colonie.
    const Position continuing{pos.getX() + lastDirection.getX(), pos.getY() + lastDirection.getY()};
    const int currentDistance = distance(pos, colonyCenter);
    if (!(lastDirection == Position{0, 0}) &&
        std::find(pool.begin(), pool.end(), continuing) != pool.end() &&
        distance(continuing, colonyCenter) >= currentDistance) {
        return continuing;
    }

    std::vector<Position> away;
    for (const Position& candidate : pool) {
        if (distance(candidate, colonyCenter) > currentDistance) {
            away.push_back(candidate);
        }
    }
    return pickRandom(away.empty() ? pool : away);
}

bool Worker::pickUpFood(Grid& grid, const SimulationConfig& config) {
    if (!grid.isValidPosition(pos)) {
        return false;
    }
    Cell& cell = grid.getCell(pos);
    if (cell.getType() != CellType::FOOD || cell.getFoodAmount() <= 0.0) {
        return false;
    }
    carriedFood = cell.takeFood(config.foodUnitsPerTrip);
    return isCarryingFood();
}

void Worker::stepReturning(Grid& grid, Colony& colony) {
    if (isHomeCell(grid, pos)) {
        deliverFood(colony);
        return;
    }

    const Position previous = pos;
    if (moveHome(grid, true) && !(pos == previous)) {
        depositTrailPheromone(grid.getCell(pos), colony.getConfig());
    }

    if (isHomeCell(grid, pos)) {
        deliverFood(colony);
    }
}

void Worker::deliverFood(Colony& colony) {
    colony.depositFood(carriedFood);
    carriedFood = 0.0;
    pheromoneReserve = initialReserve;
    lastDirection = Position{0, 0};
    visitedThisTrip.clear();
}

void Worker::depositTrailPheromone(Cell& cell, const SimulationConfig& config) {
    // Une fraction de la réserve restante : la dose diminue à chaque case sans jamais s'annuler.
    const double amount = pheromoneReserve * config.pheromoneDepositRatio;
    if (amount <= 0.0) {
        return;
    }
    cell.setPheromoneLevel(cell.getPheromoneLevel() + amount, config.pheromoneSaturation);
    pheromoneReserve -= amount;
}

WorkerStage Worker::getStage() const {
    if (ageHours < minorAgeHours) {
        return WorkerStage::MINOR;
    }
    return WorkerStage::MAJOR;
}

bool Worker::isMinor() const {
    return getStage() == WorkerStage::MINOR;
}

bool Worker::isCarryingFood() const {
    return carriedFood > 0.0;
}

double Worker::getPheromoneReserve() const {
    return pheromoneReserve;
}

void Worker::dropFoodIfCarrying(Grid& grid) {
    if (!isCarryingFood()) {
        return;
    }
    if (grid.isValidPosition(pos)) {
        grid.getCell(pos).dropFood(carriedFood);
    }
    carriedFood = 0.0;
}
