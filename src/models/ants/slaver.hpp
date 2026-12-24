#ifndef ANT_PROJECT_MODELS_SLAVER_HPP
#define ANT_PROJECT_MODELS_SLAVER_HPP

#include "models/ants/ant.hpp"
#include "models/position.hpp"

class Slaver : public Ant {
public:
    Slaver(int id,
           const Position& startPos,
           const Position& colonyCenter,
           int maxAgeHours);

    void step(Grid& grid, Colony& colony) override;

    int getStolenLarvae() const;
    bool isReturning() const;
    bool hasEscaped() const;
    void captureLarvae(int count);

protected:
    double getDailyRation(const SimulationConfig& config) const override;
    int getMaxHungerDays(const SimulationConfig& config) const override;
    bool takeRation(Grid& grid, Colony& colony, double ration) override;
    bool isHomeCell(const Grid& grid, const Position& p) const override;
    Position getHome() const override;

private:
    void escape();

    int stolenLarvae = 0;
    bool returningToEnemyNest = false;
    bool escaped = false;
    Position entryCorner;
};

#endif
