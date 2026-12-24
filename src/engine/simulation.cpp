#include "simulation.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>

#include "map_generator.hpp"
#include "../models/ants/ant.hpp"

namespace {
// Un coin occupé par un obstacle est remplacé par la case libre la plus proche.
Position entryPointNear(const Grid& grid, const Position& corner) {
    const int maxRadius = std::max(grid.getWidth(), grid.getHeight());
    for (int radius = 0; radius < maxRadius; ++radius) {
        for (int dy = -radius; dy <= radius; ++dy) {
            for (int dx = -radius; dx <= radius; ++dx) {
                const Position candidate(corner.getX() + dx, corner.getY() + dy);
                if (grid.isValidPosition(candidate) && !grid.getCell(candidate).isObstacle()) {
                    return candidate;
                }
            }
        }
    }
    return corner;
}

SimulationConfig validatedConfig(const SimulationConfig& config) {
    if (config.hoursPerDay <= 0 || config.daysPerYear <= 0 || config.queenLifespanYears <= 0 ||
        config.slaverMinIntervalDays <= 0 || config.slaverMaxIntervalDays < config.slaverMinIntervalDays ||
        config.colonyExpansionThreshold <= 0) {
        throw std::invalid_argument("Parametres de temps ou de population invalides");
    }
    const auto probability = [](double value) {
        return std::isfinite(value) && value >= 0.0 && value <= 1.0;
    };
    if (!probability(config.workerBirthProbability) || !probability(config.soldierBirthProbability) ||
        config.workerBirthProbability + config.soldierBirthProbability > 1.0 ||
        !probability(config.soldierKillProbability) || !probability(config.workerExplorationRate) ||
        !probability(config.pheromoneDepositRatio) || config.pheromoneDepositRatio == 0.0 ||
        config.queenDailyFood < 0.0 || config.antDailyFood < 0.0 || config.slaverDailyFood < 0.0 ||
        config.foodUnitsPerTrip <= 0.0 || config.colonyMaxHungerDays <= 0 || config.slaverMaxHungerDays <= 0 ||
        config.birthsPerDay < 0 || config.workerMinorDays < 0 || config.scoutMinorDays < 0 ||
        config.soldierPatrolDays <= 0 || config.larvaeStolenPerAttack < 0) {
        throw std::invalid_argument("Parametres de comportement des fourmis invalides");
    }
    const auto hoursPerYear = static_cast<long long>(config.daysPerYear) * config.hoursPerDay;
    if (hoursPerYear > std::numeric_limits<int>::max() / config.queenLifespanYears ||
        static_cast<long long>(config.slaverMaxIntervalDays) * config.hoursPerDay >
            std::numeric_limits<int>::max() - hoursPerYear * config.queenLifespanYears) {
        throw std::invalid_argument("Duree de simulation trop grande");
    }
    return config;
}
}

Simulator::Simulator(const SimulationConfig& config, const std::string& logPath)
    : config_(validatedConfig(config)),
      rng_(config_.seed ? *config_.seed : std::random_device{}()),
      grid_(generateMap(config_, rng_)),
      colony_(Position(config_.gridWidth / 2, config_.gridHeight / 2), config_.initialColonyFood, config_),
      logger_(logPath) {
    Ant::seedRandom(rng_());
    colony_.initialize(grid_, config_);
    nextSlaverHour_ = computeNextSlaverHour();
    logger_.writeHeader();
    logger_.logStep(makeRecord(), config_.hoursPerDay);
}

int Simulator::computeNextSlaverHour() const {
    std::uniform_int_distribution<int> daysDist(config_.slaverMinIntervalDays, config_.slaverMaxIntervalDays);
    return currentHour_ + daysDist(rng_) * config_.hoursPerDay;
}

void Simulator::stepHour() {
    const int maxHours = config_.queenLifespanYears * config_.daysPerYear * config_.hoursPerDay;
    if (currentHour_ >= maxHours) {
        return;
    }
    ++currentHour_;

    colony_.stepAll(grid_, config_, currentHour_);

    if (currentHour_ >= nextSlaverHour_) {
        const std::array<Position, 4> corners{
            Position(0, 0),
            Position(grid_.getWidth() - 1, 0),
            Position(0, grid_.getHeight() - 1),
            Position(grid_.getWidth() - 1, grid_.getHeight() - 1)
        };
        std::uniform_int_distribution<std::size_t> cornerDist(0, corners.size() - 1);
        const int antMaxAgeHours = config_.antLifespanYears * config_.daysPerYear * config_.hoursPerDay;
        colony_.spawnSlaver(entryPointNear(grid_, corners[cornerDist(rng_)]), antMaxAgeHours);
        nextSlaverHour_ = computeNextSlaverHour();
    }
    grid_.updatePheromones();
    logger_.logStep(makeRecord(), config_.hoursPerDay);
}

EvolutionRecord Simulator::makeRecord() const {
    EvolutionRecord record;
    record.hour = currentHour_;
    record.population = static_cast<int>(colony_.getTotalPopulation());
    record.foodStock = colony_.getFoodStock();
    for (int y = 0; y < grid_.getHeight(); ++y) {
        for (int x = 0; x < grid_.getWidth(); ++x) {
            const Cell& cell = grid_.getCell(Position(x, y));
            record.totalPheromones += cell.getPheromoneLevel();
            record.exploredCells += cell.isExplored();
        }
    }
    record.minorWorkers = static_cast<int>(colony_.getWorkerCount(WorkerStage::MINOR));
    record.majorWorkers = static_cast<int>(colony_.getWorkerCount(WorkerStage::MAJOR));
    record.scouts = static_cast<int>(colony_.getCountByRole(AntRole::SCOUT));
    record.soldiers = static_cast<int>(colony_.getCountByRole(AntRole::SOLDIER));
    record.slavers = static_cast<int>(colony_.getCountByRole(AntRole::SLAVER));
    record.nestCells = static_cast<int>(colony_.getColonyCells().size());
    record.carryingWorkers = static_cast<int>(colony_.getCarryingWorkerCount());

    const ColonyStats& stats = colony_.getStats();
    record.births = stats.births;
    record.larvaeStolen = stats.larvaeStolen;
    record.larvaeRescued = stats.larvaeRescued;
    record.slaversKilled = stats.slaversKilled;
    record.slaversEscaped = stats.slaversEscaped;
    record.starvedAnts = stats.starvedAnts;
    record.foodCollected = stats.foodCollected;
    return record;
}

bool Simulator::isFinished() const {
    const int maxHours = config_.queenLifespanYears * config_.daysPerYear * config_.hoursPerDay;
    return currentHour_ >= maxHours || !colony_.isQueenAlive();
}

void Simulator::run(IViewer* viewer) {
    while (!isFinished() && (viewer == nullptr || viewer->isOpen())) {
        const int steps = viewer == nullptr ? 1 : viewer->getStepsPerFrame();
        for (int step = 0; step < steps && !isFinished(); ++step) {
            stepHour();
        }
        if (viewer != nullptr) {
            viewer->render(grid_, colony_, currentHour_);
        }
    }
}
