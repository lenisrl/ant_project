#ifndef ANT_PROJECT_MODELS_QUEEN_HPP
#define ANT_PROJECT_MODELS_QUEEN_HPP

#include "models/ants/ant.hpp"
#include "models/ants/ant_role.hpp"
#include "models/position.hpp"

class Queen : public Ant {
public:
    Queen(int id, const Position& center, int maxAgeHours);

    void step(Grid& grid, Colony& colony) override;
    void notifyAttacked();
    void resetDailyCounters();
    bool isAttackedToday() const;
    AntRole chooseBirthRole(const SimulationConfig& config);

protected:
    double getDailyRation(const SimulationConfig& config) const override;

private:
    bool attackedToday = false;
    bool firstBornDone = false;
};

#endif