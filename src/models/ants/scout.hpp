#ifndef ANT_PROJECT_MODELS_SCOUT_HPP
#define ANT_PROJECT_MODELS_SCOUT_HPP

#include "models/position.hpp"
#include "models/ants/worker.hpp"

class Scout : public Worker {
public:
    Scout(int id,
          const Position& startPos,
          const Position& center,
          int maxAgeHours,
          int minorAgeHours = 2 * 24);

    void step(Grid& grid, Colony& colony) override;

private:
    void explore(Grid& grid);
    int countUnexploredAround(const Grid& grid, const Position& center) const;
    void revealAround(Grid& grid) const;

    Position heading{0, 0};
};

#endif
