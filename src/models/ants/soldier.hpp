#ifndef ANT_PROJECT_MODELS_SOLDIER_HPP
#define ANT_PROJECT_MODELS_SOLDIER_HPP

#include "models/ants/ant.hpp"
#include "models/position.hpp"

class Colony;
class Slaver;

class Soldier : public Ant {
public:
    Soldier(int id,
            const Position& startPos,
            const Position& center,
            int maxAgeHours,
            int patrolIntervalHours = 100 * 24);

    void step(Grid& grid, Colony& colony) override;
    bool isReturningToCenter() const;
    void fightSlaver(Slaver& enemy);
    void fightSlaver(Slaver& enemy, Colony& colony);

private:
    bool chaseSlaver(Grid& grid, const Colony& colony);
    void patrol(Grid& grid);

    int patrolIntervalHours = 100 * 24;
    bool returningToCenter = false;
};

#endif
