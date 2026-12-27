#include "evolution_logger.hpp"

#include <stdexcept>

EvolutionLogger::EvolutionLogger(std::ostream& out)
    : fileStream_(), out_(out) {
}

EvolutionLogger::EvolutionLogger(const std::string& filename)
    : fileStream_(filename, std::ios::out | std::ios::trunc), out_(fileStream_) {
    if (!fileStream_.is_open()) {
        throw std::runtime_error("impossible d'ouvrir le fichier de log: " + filename);
    }
}

EvolutionLogger::~EvolutionLogger() {
    if (fileStream_.is_open()) {
        fileStream_.flush();
    }
}

void EvolutionLogger::writeHeader() {
    out_ << "# hour day population food_stock total_pheromones"
         << " minor_workers major_workers scouts soldiers slavers"
         << " births larvae_stolen larvae_rescued slavers_killed slavers_escaped"
         << " food_collected starved_ants explored_cells nest_cells carrying_workers\n";
}

void EvolutionLogger::logStep(int hour, int population, double foodStock, double totalPheromones, int hoursPerDay) {
    if (hoursPerDay <= 0) {
        throw std::invalid_argument("Le nombre d'heures par jour doit etre positif");
    }
    const int day = hour / hoursPerDay;
    out_ << hour << " "
         << day << " "
         << population << " "
         << foodStock << " "
         << totalPheromones << std::endl;
    out_.flush();
}

void EvolutionLogger::logStep(const EvolutionRecord& record, int hoursPerDay) {
    if (hoursPerDay <= 0) {
        throw std::invalid_argument("Le nombre d'heures par jour doit etre positif");
    }
    out_ << record.hour << " "
         << record.hour / hoursPerDay << " "
         << record.population << " "
         << record.foodStock << " "
         << record.totalPheromones << " "
         << record.minorWorkers << " "
         << record.majorWorkers << " "
         << record.scouts << " "
         << record.soldiers << " "
         << record.slavers << " "
         << record.births << " "
         << record.larvaeStolen << " "
         << record.larvaeRescued << " "
         << record.slaversKilled << " "
         << record.slaversEscaped << " "
         << record.foodCollected << " "
         << record.starvedAnts << " "
         << record.exploredCells << " "
         << record.nestCells << " "
         << record.carryingWorkers << std::endl;
}
