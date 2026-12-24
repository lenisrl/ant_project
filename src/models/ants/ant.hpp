#ifndef ANT_PROJECT_MODELS_ANT_HPP
#define ANT_PROJECT_MODELS_ANT_HPP

#include <cstdint>
#include <random>
#include <vector>

#include "models/ants/ant_role.hpp"
#include "models/position.hpp"

class Grid;
class Colony;
struct SimulationConfig;

class Ant {
    friend class Soldier;
public:
    Ant(int id,
        AntRole role,
        const Position& startPos,
        const Position& center,
        int maxAge);
    virtual ~Ant() = default;

    int getId() const;
    AntRole getRole() const;
    const Position& getPosition() const;
    void setPosition(const Position& p);
    int getAgeHours() const;
    bool isAlive() const;
    int getDaysWithoutFood() const;

    virtual void step(Grid& grid, Colony& colony) = 0;
    virtual void advanceAge();

    static std::mt19937& randomGenerator();
    static void seedRandom(std::uint32_t seed);

protected:
    void recordStep(const Position& p);
    void eat(Grid& grid, Colony& colony);
    bool moveTo(Grid& grid, const Position& next);
    bool moveHome(Grid& grid, bool requireExplored);
    bool moveToward(Grid& grid, const Position& target, bool requireExplored);
    std::vector<Position> walkableNeighbors(const Grid& grid, bool requireExplored) const;

    virtual double getDailyRation(const SimulationConfig& config) const;
    virtual int getMaxHungerDays(const SimulationConfig& config) const;
    virtual bool takeRation(Grid& grid, Colony& colony, double ration);
    virtual bool isHomeCell(const Grid& grid, const Position& p) const;
    virtual Position getHome() const;

    static int distance(const Position& a, const Position& b);
    static Position pickRandom(const std::vector<Position>& positions);

    int id;
    AntRole role;
    Position pos;
    Position colonyCenter;
    int ageHours;
    int maxAgeHours;
    bool alive;
    std::vector<Position> pathMemory;
    int hoursSinceMeal = 0;
    int daysWithoutFood = 0;
};

#endif
