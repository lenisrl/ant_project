#include "models/ants/scout.hpp"

#include <algorithm>
#include <vector>

#include "models/ants/ant_role.hpp"
#include "models/cell.hpp"
#include "models/grid.hpp"

Scout::Scout(int id,
             const Position& startPos,
             const Position& center,
             int maxAgeHours,
             int minorAgeHours)
    : Worker(id, AntRole::SCOUT, startPos, center, maxAgeHours, 0.0, minorAgeHours) {}

void Scout::step(Grid& grid, Colony& colony) {
    if (!isAlive()) {
        return;
    }

    advanceAge();
    eat(grid, colony);
    if (!isAlive()) {
        return;
    }

    if (isMinor()) {
        wanderInNest(grid);
        return;
    }
    explore(grid);
}

void Scout::explore(Grid& grid) {
    const std::vector<Position> candidates = walkableNeighbors(grid, false);
    if (candidates.empty()) {
        return;
    }

    // L'éclaireur se dirige vers la case qui lui révélera le plus de terrain inconnu.
    int bestReveal = 0;
    std::vector<Position> bestCells;
    for (const Position& candidate : candidates) {
        const int reveal = countUnexploredAround(grid, candidate);
        if (reveal > bestReveal) {
            bestReveal = reveal;
            bestCells.assign(1, candidate);
        } else if (reveal > 0 && reveal == bestReveal) {
            bestCells.push_back(candidate);
        }
    }

    // En zone connue, garder son cap permet d'atteindre la frontière plus vite qu'une marche au hasard.
    Position next{pos.getX() + heading.getX(), pos.getY() + heading.getY()};
    if (!bestCells.empty()) {
        next = pickRandom(bestCells);
    } else if (heading == Position{0, 0} ||
               std::find(candidates.begin(), candidates.end(), next) == candidates.end()) {
        next = pickRandom(candidates);
    }

    const Position previous = pos;
    if (moveTo(grid, next)) {
        heading = Position{pos.getX() - previous.getX(), pos.getY() - previous.getY()};
        revealAround(grid);
    }
}

int Scout::countUnexploredAround(const Grid& grid, const Position& center) const {
    int count = 0;
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const Position cell{center.getX() + dx, center.getY() + dy};
            if (grid.isValidPosition(cell) && !grid.getCell(cell).isExplored()) {
                ++count;
            }
        }
    }
    return count;
}

void Scout::revealAround(Grid& grid) const {
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            const Position cell{pos.getX() + dx, pos.getY() + dy};
            if (grid.isValidPosition(cell)) {
                grid.getCell(cell).setExplore();
            }
        }
    }
}
