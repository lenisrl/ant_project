#ifndef ANT_PROJECT_MODELS_COLONY_HPP
#define ANT_PROJECT_MODELS_COLONY_HPP

#include <cstddef>
#include <memory>
#include <vector>

#include "../config.hpp"
#include "ants/ant_role.hpp"
#include "ants/worker_stage.hpp"
#include "position.hpp"

class Ant;
class Grid;
class Queen;
class Slaver;

// Compteurs cumulés depuis le début de la simulation.
struct ColonyStats {
    int births = 0;
    int larvaeStolen = 0;
    int larvaeRescued = 0;
    int slaversKilled = 0;
    int slaversEscaped = 0;
    int starvedAnts = 0;
    double foodCollected = 0.0;
};

class Colony {
public:
    Colony(const Position& centerPos, double initialFood, const SimulationConfig& config = {});
    ~Colony();

    Colony(const Colony&) = delete;
    Colony& operator=(const Colony&) = delete;
    Colony(Colony&&) noexcept = default;
    Colony& operator=(Colony&&) noexcept = default;

    void initialize(Grid& grid, const SimulationConfig& config);

    const Position& getCenter() const;
    const SimulationConfig& getConfig() const;
    double getFoodStock() const;
    void depositFood(double amount);
    bool consumeFood(double amount);

    void spawnAnt(AntRole role, const Position& pos, int maxAgeHours, const SimulationConfig& config);
    void spawnSlaver(const Position& corner, int maxAgeHours);
    void rescueLarvae(int count);
    void notifyQueenAttacked();
    void recordLarvaeStolen(int count);

    void updateExpansion(Grid& grid, int expansionThreshold);
    void stepAll(Grid& grid, const SimulationConfig& config, int currentHour);

    bool isQueenAlive() const;
    size_t getTotalPopulation() const;
    size_t getCountByRole(AntRole role) const;
    size_t getWorkerCount(WorkerStage stage) const;
    size_t getCarryingWorkerCount() const;
    const ColonyStats& getStats() const;

    const std::vector<Position>& getColonyCells() const;
    const std::vector<std::unique_ptr<Ant>>& getMembers() const;
    const std::vector<std::unique_ptr<Slaver>>& getIntruders() const;
    int getPendingLarvaeBonus() const;

private:
    void rebuildOccupancy(Grid& grid) const;
    Position findBirthCell(const Grid& grid) const;
    void resolveFights(const SimulationConfig& config);

    SimulationConfig config_;
    Position center_;
    double foodStock_ = 0.0;
    int pendingLarvaeBonus_ = 0;
    int nextAntId_ = 1;
    ColonyStats stats_;
    std::vector<Position> colonyCells_;
    std::unique_ptr<Queen> queen_;
    std::vector<std::unique_ptr<Ant>> members_;
    std::vector<std::unique_ptr<Slaver>> intruders_;
};

#endif