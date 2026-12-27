#ifndef ANT_PROJECT_ENGINE_SIMULATION_HPP
#define ANT_PROJECT_ENGINE_SIMULATION_HPP

#include <random>
#include <string>

#include "../config.hpp"
#include "../models/grid.hpp"
#include "../models/colony.hpp"
#include "evolution_logger.hpp"

class IViewer {
public:
    virtual ~IViewer() = default;
    virtual void render(const Grid& grid, const Colony& colony, int currentHour) = 0;
    virtual bool isOpen() const = 0;
    virtual int getStepsPerFrame() const { return 1; }
};

class Simulator {
public:
    Simulator(const SimulationConfig& config, const std::string& logPath = "evolution.txt");

    void run(IViewer* viewer = nullptr);
    void stepHour();
    bool isFinished() const;

    int getCurrentHour() const { return currentHour_; }
    const SimulationConfig& getConfig() const { return config_; }
    Grid& getGrid() { return grid_; }
    const Grid& getGrid() const { return grid_; }
    Colony& getColony() { return colony_; }
    const Colony& getColony() const { return colony_; }

private:
    int computeNextSlaverHour() const;
    EvolutionRecord makeRecord() const;

    SimulationConfig config_;
    mutable std::mt19937 rng_;
    Grid grid_;
    Colony colony_;
    EvolutionLogger logger_;
    int currentHour_ = 0;
    int nextSlaverHour_ = 0;
};

#endif