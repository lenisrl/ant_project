#include "models/ants/ant.hpp"

#include <algorithm>
#include <cstdlib>

#include "config.hpp"
#include "models/ants/ant_role.hpp"
#include "models/cell.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"
#include "models/position.hpp"

Ant::Ant(int id,
         AntRole role,
         const Position& startPos,
         const Position& center,
         int maxAge)
    : id(id),
      role(role),
      pos(startPos),
      colonyCenter(center),
      ageHours(0),
      maxAgeHours(maxAge),
      alive(maxAge > 0),
      pathMemory() {
    pathMemory.push_back(startPos);
}

int Ant::getId() const {
    return id;
}

AntRole Ant::getRole() const {
    return role;
}

const Position& Ant::getPosition() const {
    return pos;
}

void Ant::setPosition(const Position& p) {
    pos = p;
}

int Ant::getAgeHours() const {
    return ageHours;
}

bool Ant::isAlive() const {
    return alive;
}

int Ant::getDaysWithoutFood() const {
    return daysWithoutFood;
}

void Ant::advanceAge() {
    if (!alive) {
        return;
    }

    ++ageHours;
    if (ageHours >= maxAgeHours) {
        alive = false;
    }
}

std::mt19937& Ant::randomGenerator() {
    static std::mt19937 rng{std::random_device{}()};
    return rng;
}

void Ant::seedRandom(std::uint32_t seed) {
    randomGenerator().seed(seed);
}

void Ant::recordStep(const Position& p) {
    // Un retour sur une case déjà mémorisée supprime la boucle : le chemin reste le plus court connu.
    // La recherche part de la fin, car une fourmi qui recule retrouve presque toujours une case récente.
    const auto known = std::find(pathMemory.rbegin(), pathMemory.rend(), p);
    if (known != pathMemory.rend()) {
        pathMemory.erase(known.base(), pathMemory.end());
        return;
    }
    pathMemory.push_back(p);
}

void Ant::eat(Grid& grid, Colony& colony) {
    const SimulationConfig& config = colony.getConfig();
    if (!alive || ++hoursSinceMeal < config.hoursPerDay) {
        return;
    }
    hoursSinceMeal = 0;

    if (takeRation(grid, colony, getDailyRation(config))) {
        daysWithoutFood = 0;
        return;
    }
    ++daysWithoutFood;
    if (daysWithoutFood >= getMaxHungerDays(config)) {
        alive = false;
    }
}

bool Ant::moveTo(Grid& grid, const Position& next) {
    if (next == pos) {
        return true;
    }
    if (!grid.isValidPosition(next) || grid.getCell(next).isObstacle() || !grid.hasRoom(next)) {
        return false;
    }

    if (grid.isValidPosition(pos)) {
        grid.removeOccupant(pos);
    }
    grid.addOccupant(next);
    grid.recordPassage(next);
    pos = next;

    if (isHomeCell(grid, next)) {
        pathMemory.assign(1, next);
    } else {
        recordStep(next);
    }
    return true;
}

bool Ant::moveHome(Grid& grid, bool requireExplored) {
    if (pathMemory.size() >= 2 && pathMemory.back() == pos && isHomeCell(grid, pathMemory.front())) {
        return moveTo(grid, pathMemory[pathMemory.size() - 2]);
    }
    return moveToward(grid, getHome(), requireExplored);
}

bool Ant::moveToward(Grid& grid, const Position& target, bool requireExplored) {
    const std::vector<Position> candidates = walkableNeighbors(grid, requireExplored);
    if (candidates.empty()) {
        return false;
    }

    int bestDistance = distance(pos, target);
    std::vector<Position> closer;
    for (const Position& candidate : candidates) {
        const int d = distance(candidate, target);
        if (d < bestDistance) {
            bestDistance = d;
            closer.clear();
        }
        if (d == bestDistance && d < distance(pos, target)) {
            closer.push_back(candidate);
        }
    }

    // Sans case plus proche, un pas au hasard permet de contourner l'obstacle.
    return moveTo(grid, pickRandom(closer.empty() ? candidates : closer));
}

std::vector<Position> Ant::walkableNeighbors(const Grid& grid, bool requireExplored) const {
    std::vector<Position> result;
    result.reserve(8);
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) {
                continue;
            }
            const Position next{pos.getX() + dx, pos.getY() + dy};
            if (!grid.hasRoom(next)) {
                continue;
            }
            if (requireExplored && !grid.getCell(next).isExplored()) {
                continue;
            }
            result.push_back(next);
        }
    }
    return result;
}

double Ant::getDailyRation(const SimulationConfig& config) const {
    return config.antDailyFood;
}

int Ant::getMaxHungerDays(const SimulationConfig& config) const {
    return config.colonyMaxHungerDays;
}

bool Ant::takeRation(Grid&, Colony& colony, double ration) {
    return colony.consumeFood(ration);
}

bool Ant::isHomeCell(const Grid& grid, const Position& p) const {
    return grid.isValidPosition(p) && grid.getCell(p).getType() == CellType::COLONY;
}

Position Ant::getHome() const {
    return colonyCenter;
}

int Ant::distance(const Position& a, const Position& b) {
    return std::max(std::abs(a.getX() - b.getX()), std::abs(a.getY() - b.getY()));
}

Position Ant::pickRandom(const std::vector<Position>& positions) {
    std::uniform_int_distribution<std::size_t> dist(0, positions.size() - 1);
    return positions[dist(randomGenerator())];
}
