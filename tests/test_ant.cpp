#include <gtest/gtest.h>

class Grid; class Colony;

#include "models/ants/ant.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"

namespace {

class DummyAnt : public Ant {
public:
    DummyAnt(int id,
             AntRole role,
             const Position& startPos,
             const Position& center,
             int maxAge)
        : Ant(id, role, startPos, center, maxAge) {}

    void step(Grid&, Colony&) override {
        advanceAge();
        recordStep(pos);
    }

    const std::vector<Position>& getPathMemory() const {
        return pathMemory;
    }

    void record(const Position& p) {
        recordStep(p);
    }

    bool move(Grid& grid, const Position& next) {
        return moveTo(grid, next);
    }

    bool goHome(Grid& grid) {
        return moveHome(grid, false);
    }

    void feed(Grid& grid, Colony& colony) {
        eat(grid, colony);
    }
};

}

TEST(AntTest, InitializesAttributesAndStateProperly) {
    const Position start{105, 100};
    const Position center{105, 100};
    const DummyAnt ant(1, AntRole::WORKER, start, center, 8760);

    EXPECT_EQ(ant.getId(), 1);
    EXPECT_EQ(ant.getRole(), AntRole::WORKER);
    EXPECT_EQ(ant.getPosition(), start);
    EXPECT_EQ(ant.getAgeHours(), 0);
    EXPECT_TRUE(ant.isAlive());
}

TEST(AntTest, AdvancesAgeAndDiesAtMaxAge) {
    const Position pos{10, 20};
    const Position center{105, 100};
    DummyAnt ant(2, AntRole::SCOUT, pos, center, 2);

    ant.advanceAge();
    EXPECT_EQ(ant.getAgeHours(), 1);
    EXPECT_TRUE(ant.isAlive());

    ant.advanceAge();
    EXPECT_EQ(ant.getAgeHours(), 2);
    EXPECT_FALSE(ant.isAlive());
}

TEST(AntTest, UpdatesPositionAndRecordsPath) {
    const Position p0{105, 100};
    const Position p1{106, 100};
    const Position p2{106, 101};
    DummyAnt ant(3, AntRole::SOLDIER, p0, p0, 100);

    ant.setPosition(p1);
    EXPECT_EQ(ant.getPosition(), p1);

    Grid* dummyGrid = nullptr;
    Colony* dummyColony = nullptr;
    (void)dummyGrid;
    (void)dummyColony;

    struct FakeGrid {};
    struct FakeColony {};
    (void)sizeof(FakeGrid);
    (void)sizeof(FakeColony);

    ant.setPosition(p2);
    EXPECT_EQ(ant.getPosition(), p2);
}

TEST(AntTest, PathMemoryDropsLoops) {
    const Position center{0, 0};
    DummyAnt ant(4, AntRole::WORKER, center, center, 100);

    ant.record(Position(1, 0));
    ant.record(Position(2, 0));
    ant.record(Position(2, 1));
    ant.record(Position(1, 0));

    const std::vector<Position> expected{Position(0, 0), Position(1, 0)};
    EXPECT_EQ(ant.getPathMemory(), expected);
}

TEST(AntTest, MoveRespectsObstaclesCapacityAndResetsPathAtHome) {
    SimulationConfig config;
    config.maxCellCapacity = 1;
    Grid grid(5, 5, config);
    grid.setCell(Position(2, 2), Cell(CellType::COLONY));
    grid.setCell(Position(1, 0), Cell(CellType::OBSTACLE));
    DummyAnt ant(5, AntRole::WORKER, Position(0, 0), Position(2, 2), 100);
    grid.addOccupant(ant.getPosition());

    EXPECT_FALSE(ant.move(grid, Position(1, 0)));
    grid.addOccupant(Position(0, 1));
    EXPECT_FALSE(ant.move(grid, Position(0, 1)));
    EXPECT_TRUE(ant.move(grid, Position(1, 1)));
    EXPECT_EQ(grid.getOccupancy(Position(0, 0)), 0);
    EXPECT_EQ(grid.getOccupancy(Position(1, 1)), 1);
    EXPECT_EQ(grid.getTraffic(Position(1, 1)), 1);
    EXPECT_EQ(grid.getTraffic(Position(0, 1)), 0);
    EXPECT_EQ(ant.getPathMemory().size(), 2u);

    EXPECT_TRUE(ant.move(grid, Position(2, 2)));
    const std::vector<Position> home{Position(2, 2)};
    EXPECT_EQ(ant.getPathMemory(), home);
}

TEST(AntTest, MoveHomeWalksBackAlongMemorizedPath) {
    Grid grid(5, 5);
    grid.setCell(Position(0, 0), Cell(CellType::COLONY));
    DummyAnt ant(6, AntRole::WORKER, Position(0, 0), Position(0, 0), 100);
    ASSERT_TRUE(ant.move(grid, Position(1, 1)));
    ASSERT_TRUE(ant.move(grid, Position(2, 1)));
    ASSERT_TRUE(ant.move(grid, Position(3, 2)));

    EXPECT_TRUE(ant.goHome(grid));
    EXPECT_EQ(ant.getPosition(), Position(2, 1));
    EXPECT_TRUE(ant.goHome(grid));
    EXPECT_EQ(ant.getPosition(), Position(1, 1));
    EXPECT_TRUE(ant.goHome(grid));
    EXPECT_EQ(ant.getPosition(), Position(0, 0));
}

TEST(AntTest, MoveHomeGoesAroundObstaclesWithoutMemory) {
    Grid grid(5, 5);
    for (int y = 0; y < 4; ++y) {
        grid.setCell(Position(2, y), Cell(CellType::OBSTACLE));
    }
    const Position center{4, 0};
    DummyAnt ant(7, AntRole::WORKER, Position(0, 0), center, 1000);
    Ant::seedRandom(42);

    for (int h = 0; h < 1000 && !(ant.getPosition() == center); ++h) {
        ant.goHome(grid);
    }
    EXPECT_EQ(ant.getPosition(), center);
}

TEST(AntTest, EatsOncePerDayFromColonyStock) {
    Grid grid(3, 3);
    Colony colony(Position(1, 1), 1.0);
    DummyAnt ant(8, AntRole::WORKER, Position(1, 1), Position(1, 1), 1000);

    for (int h = 0; h < 23; ++h) {
        ant.feed(grid, colony);
    }
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 1.0);
    ant.feed(grid, colony);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.999);
    EXPECT_EQ(ant.getDaysWithoutFood(), 0);
}
