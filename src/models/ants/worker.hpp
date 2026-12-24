#ifndef ANT_PROJECT_MODELS_WORKER_HPP
#define ANT_PROJECT_MODELS_WORKER_HPP

#include <set>
#include <vector>

#include "models/ants/ant.hpp"
#include "models/ants/ant_role.hpp"
#include "models/ants/worker_stage.hpp"
#include "models/position.hpp"

class Cell;

class Worker : public Ant {
public:
    Worker(int id,
           const Position& startPos,
           const Position& center,
           int maxAgeHours,
           double reserve,
           int minorAgeHours = 15 * 24);

    void step(Grid& grid, Colony& colony) override;
    WorkerStage getStage() const;
    bool isMinor() const;
    bool isCarryingFood() const;
    double getPheromoneReserve() const;
    void dropFoodIfCarrying(Grid& grid);

protected:
    Worker(int id,
           AntRole role,
           const Position& startPos,
           const Position& center,
           int maxAgeHours,
           double reserve,
           int minorAgeHours);

    void wanderInNest(Grid& grid);

private:
    void stepSearching(Grid& grid, Colony& colony);
    void stepReturning(Grid& grid, Colony& colony);
    Position chooseSearchStep(const Grid& grid, const std::vector<Position>& pool,
                              const SimulationConfig& config) const;
    bool pickUpFood(Grid& grid, const SimulationConfig& config);
    void deliverFood(Colony& colony);
    void depositTrailPheromone(Cell& cell, const SimulationConfig& config);

    double carriedFood = 0.0;
    double pheromoneReserve = 0.0;
    double initialReserve = 500.0;
    Position lastDirection{0, 0};
    int minorAgeHours = 15 * 24;
    std::set<Position> visitedThisTrip;
};

#endif
