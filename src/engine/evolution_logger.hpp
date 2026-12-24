#ifndef ANT_PROJECT_ENGINE_EVOLUTION_LOGGER_HPP
#define ANT_PROJECT_ENGINE_EVOLUTION_LOGGER_HPP

#include <fstream>
#include <ostream>
#include <string>

struct EvolutionRecord {
    int hour = 0;
    int population = 0;
    double foodStock = 0.0;
    double totalPheromones = 0.0;
    int minorWorkers = 0;
    int majorWorkers = 0;
    int scouts = 0;
    int soldiers = 0;
    int slavers = 0;
    int births = 0;
    int larvaeStolen = 0;
    int larvaeRescued = 0;
    int slaversKilled = 0;
    int slaversEscaped = 0;
    double foodCollected = 0.0;
    int starvedAnts = 0;
    int exploredCells = 0;
    int nestCells = 0;
    int carryingWorkers = 0;
};

class EvolutionLogger {
public:
    explicit EvolutionLogger(std::ostream& out);
    explicit EvolutionLogger(const std::string& filename);
    ~EvolutionLogger();

    EvolutionLogger(const EvolutionLogger&) = delete;
    EvolutionLogger& operator=(const EvolutionLogger&) = delete;

    void writeHeader();
    void logStep(int hour, int population, double foodStock, double totalPheromones, int hoursPerDay = 24);
    void logStep(const EvolutionRecord& record, int hoursPerDay = 24);

private:
    std::ofstream fileStream_;
    std::ostream& out_;
};

#endif
