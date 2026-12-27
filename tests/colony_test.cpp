#include <gtest/gtest.h>

#include "engine/simulation.hpp"
#include "models/ants/ant_role.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"
#include "models/ants/ant.hpp"
#include <cstdint>
#include <stdexcept>

TEST(ColonyTests, ColonyConstructorTests)
{
    const Colony colony(Position(2, 3), 50);

    EXPECT_EQ(colony.getCenter(), Position(2, 3));
    EXPECT_EQ(colony.getFoodStock(), 50);
    EXPECT_TRUE(colony.getMembers().empty());
}

TEST(ColonyTests, ColonyDepositAndConsumeFoodTests)
{
    Colony colony(Position(0, 0), 10);

    colony.depositFood(15);
    EXPECT_EQ(colony.getFoodStock(), 25);

    EXPECT_TRUE(colony.consumeFood(20));
    EXPECT_EQ(colony.getFoodStock(), 5);

    EXPECT_FALSE(colony.consumeFood(10));
    EXPECT_EQ(colony.getFoodStock(), 5);
}

TEST(ColonyTests, ColonyHandlesFractionalFoodUnits)
{
    Colony colony(Position(0, 0), 0.02);

    EXPECT_TRUE(colony.consumeFood(0.01));
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.01);
    EXPECT_TRUE(colony.consumeFood(0.001));
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.009);
    EXPECT_FALSE(colony.consumeFood(0.01));
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.009);

    colony.depositFood(0.5);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.509);
}

TEST(ColonyTests, QueenAliveAndPopulationTracking)
{
    SimulationConfig config;
    Grid grid(21, 21);
    Colony colony(Position(10, 10), 10);
    colony.initialize(grid, config);

    EXPECT_TRUE(colony.isQueenAlive());
    EXPECT_EQ(colony.getTotalPopulation(), 1u);
    EXPECT_EQ(colony.getCountByRole(AntRole::QUEEN), 1u);
    EXPECT_EQ(colony.getCountByRole(AntRole::WORKER), 0u);
    EXPECT_EQ(colony.getCountByRole(AntRole::SCOUT), 0u);
    EXPECT_EQ(colony.getCountByRole(AntRole::SOLDIER), 0u);
}

TEST(ColonyTests, SpawnAntAddsMemberAndUpdatesRoleCount)
{
    SimulationConfig config;
    Grid grid(21, 21);
    Colony colony(Position(10, 10), 10);
    colony.initialize(grid, config);

    const size_t before = colony.getTotalPopulation();
    colony.spawnAnt(AntRole::SCOUT, Position(10, 10), 8760, config);

    EXPECT_EQ(colony.getTotalPopulation(), before + 1);
    EXPECT_EQ(colony.getCountByRole(AntRole::SCOUT), 1u);
}

TEST(ColonyTests, SpawnSlaverAndRescueLarvae)
{
    Colony colony(Position(10, 10), 10);

    colony.spawnSlaver(Position(0, 0), 8760);
    EXPECT_EQ(colony.getCountByRole(AntRole::SLAVER), 1u);

    colony.rescueLarvae(2);
    EXPECT_NO_THROW(colony.rescueLarvae(2));
}

TEST(ColonyTests, StepAllAdvancesColonyWithoutError)
{
    SimulationConfig config;
    Grid grid(21, 21);
    Colony colony(Position(10, 10), 10);
    colony.initialize(grid, config);

    colony.stepAll(grid, config, 1);
    EXPECT_TRUE(colony.isQueenAlive());
    EXPECT_EQ(colony.getTotalPopulation(), 1u);
}

TEST(ColonyTests, ExpansionFailureIsAtomicAndDoesNotReplaceFoodOrObstacles)
{
    const Position center(1, 1);
    Grid grid(3, 3);
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 3; ++x)
            grid.setCell(Position(x, y), Cell(CellType::OBSTACLE));
    grid.setCell(center, Cell(CellType::COLONY));
    Cell empty;
    empty.setPheromoneLevel(13.0);
    empty.setExplore();
    grid.setCell(Position(0, 1), empty);
    Cell food(CellType::FOOD);
    food.addFoodAmount(42.0);
    grid.setCell(Position(2, 1), food);
    SimulationConfig config;
    Colony colony(center, 7);
    for (int id = 0; id < 201; ++id)
        colony.spawnAnt(AntRole::WORKER, center, 10, config);

    EXPECT_THROW(colony.updateExpansion(grid, 100), std::runtime_error);
    EXPECT_EQ(colony.getColonyCells().size(), 1u);
    EXPECT_EQ(colony.getTotalPopulation(), 201u);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 7.0);
    EXPECT_EQ(grid.getCell(center).getType(), CellType::COLONY);
    EXPECT_EQ(grid.getCell(Position(0, 1)).getType(), CellType::EMPTY);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(0, 1)).getPheromoneLevel(), 13.0);
    EXPECT_TRUE(grid.getCell(Position(0, 1)).isExplored());
    EXPECT_EQ(grid.getCell(Position(2, 1)).getType(), CellType::FOOD);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(2, 1)).getFoodAmount(), 42.0);
    for (int x = 0; x < 3; ++x)
    {
        EXPECT_EQ(grid.getCell(Position(x, 0)).getType(), CellType::OBSTACLE);
        EXPECT_EQ(grid.getCell(Position(x, 2)).getType(), CellType::OBSTACLE);
    }

    colony.updateExpansion(grid, 200);
    EXPECT_EQ(colony.getColonyCells().size(), 2u);
    EXPECT_EQ(grid.getCell(Position(0, 1)).getType(), CellType::COLONY);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(2, 1)).getFoodAmount(), 42.0);
}

TEST(ColonyTests, ExpansionStartsFromAllExistingNestCells)
{
    Grid grid(5, 1);
    grid.setCell(Position(0, 0), Cell(CellType::COLONY));
    grid.setCell(Position(1, 0), Cell(CellType::COLONY));
    SimulationConfig config;
    Colony colony(Position(0, 0), 0);
    for (int id = 0; id < 4; ++id)
        colony.spawnAnt(AntRole::WORKER, colony.getCenter(), 10, config);
    colony.updateExpansion(grid, 1);
    EXPECT_EQ(colony.getColonyCells().size(), 4u);
    for (int x = 0; x < 4; ++x)
        EXPECT_EQ(grid.getCell(Position(x, 0)).getType(), CellType::COLONY);
    EXPECT_EQ(grid.getCell(Position(4, 0)).getType(), CellType::EMPTY);
}

TEST(ColonyTests, InvalidExpansionThresholdDoesNotChangeNest)
{
    Grid grid(3, 3);
    const Position center(1, 1);
    grid.setCell(center, Cell(CellType::COLONY));
    Colony colony(center, 0);
    EXPECT_THROW(colony.updateExpansion(grid, 0), std::invalid_argument);
    EXPECT_THROW(colony.updateExpansion(grid, -1), std::invalid_argument);
    EXPECT_EQ(colony.getColonyCells().size(), 1u);
    EXPECT_EQ(grid.getCell(center).getType(), CellType::COLONY);
}

TEST(ColonyTests, QueenAgesAtTheNestAndOnlyLivingAntsCount)
{
    const Position center(1, 1);
    Grid grid(3, 3);
    SimulationConfig config;
    config.queenLifespanYears = 1;
    config.daysPerYear = 1;
    config.hoursPerDay = 2;
    Colony colony(center, 0);
    colony.initialize(grid, config);
    colony.spawnAnt(AntRole::WORKER, center, 0, config);
    EXPECT_EQ(colony.getTotalPopulation(), 1u);
    colony.stepAll(grid, config, 1);
    EXPECT_TRUE(colony.isQueenAlive());
    EXPECT_EQ(colony.getTotalPopulation(), 1u);
    colony.stepAll(grid, config, 2);
    EXPECT_FALSE(colony.isQueenAlive());
    EXPECT_EQ(colony.getTotalPopulation(), 0u);
}

TEST(ColonyTests, ColonyExpandTests)
{
    Grid grid(5, 5);
    const Position center(2, 2);
    Cell nest(CellType::COLONY);
    nest.addFoodAmount(2.0);
    grid.setCell(center, nest);
    SimulationConfig config;
    Colony colony(center, 2);

    for (int population = 0; population <= 201; ++population)
    {
        if (population > 0)
            colony.spawnAnt(AntRole::WORKER, center, 10, config);
        if (population != 0 && population != 100 && population != 101 &&
            population != 200 && population != 201)
            continue;
        colony.updateExpansion(grid, 100);
        const size_t expected = population <= 100 ? 1 : (population <= 200 ? 2 : 3);
        EXPECT_EQ(colony.getColonyCells().size(), expected);
        EXPECT_EQ(colony.getTotalPopulation(), static_cast<size_t>(population));
        EXPECT_DOUBLE_EQ(grid.getCell(center).getFoodAmount(), 2.0);
        int occupied = 0;
        for (int y = 0; y < grid.getHeight(); ++y)
            for (int x = 0; x < grid.getWidth(); ++x)
                occupied += grid.getCell(Position(x, y)).getType() == CellType::COLONY;
        EXPECT_EQ(static_cast<size_t>(occupied), expected);
    }

    for (const auto& ant : colony.getMembers())
        for (int hour = 0; hour < 10; ++hour)
            ant->advanceAge();
    colony.updateExpansion(grid, 100);
    EXPECT_EQ(colony.getTotalPopulation(), 0u);
    EXPECT_EQ(colony.getColonyCells().size(), 3u);
}

TEST(ColonyTests, FirstBornIsAlwaysAScout)
{
    for (std::uint32_t seed = 0; seed < 20; ++seed)
    {
        Ant::seedRandom(seed);
        SimulationConfig config;
        config.workerBirthProbability = 1.0;
        config.soldierBirthProbability = 0.0;
        Grid grid(21, 21);
        Colony colony(Position(10, 10), 10.0);
        colony.initialize(grid, config);

        colony.stepAll(grid, config, config.hoursPerDay);

        ASSERT_EQ(colony.getMembers().size(), 2u);
        EXPECT_EQ(colony.getMembers()[0]->getRole(), AntRole::SCOUT);
        EXPECT_EQ(colony.getMembers()[1]->getRole(), AntRole::WORKER);
    }
}

TEST(ColonyTests, BirthRolesFollowConfiguredProbabilities)
{
    Ant::seedRandom(7);
    SimulationConfig config;
    config.birthsPerDay = 1000;
    config.colonyExpansionThreshold = 100000;
    Grid grid(21, 21);
    Colony colony(Position(10, 10), 1000.0);
    colony.initialize(grid, config);

    colony.stepAll(grid, config, config.hoursPerDay);

    const double total = static_cast<double>(colony.getMembers().size());
    EXPECT_NEAR(colony.getCountByRole(AntRole::WORKER) / total, 0.80, 0.05);
    EXPECT_NEAR(colony.getCountByRole(AntRole::SOLDIER) / total, 0.15, 0.04);
    EXPECT_NEAR(colony.getCountByRole(AntRole::SCOUT) / total, 0.05, 0.03);
}

TEST(ColonyTests, RescuedLarvaeHatchEvenOnADayWithoutBirths)
{
    SimulationConfig config;
    Grid grid(21, 21);
    Colony colony(Position(10, 10), 10.0);
    colony.initialize(grid, config);

    colony.notifyQueenAttacked();
    colony.rescueLarvae(2);
    colony.stepAll(grid, config, config.hoursPerDay);
    EXPECT_EQ(colony.getTotalPopulation(), 3u);
    EXPECT_EQ(colony.getPendingLarvaeBonus(), 0);

    colony.rescueLarvae(2);
    colony.stepAll(grid, config, 2 * config.hoursPerDay);
    EXPECT_EQ(colony.getTotalPopulation(), 7u);
}

TEST(ColonyTests, NewbornsAreSpreadOverNestCellsWithRoom)
{
    SimulationConfig config;
    config.maxColonyCellCapacity = 2;
    config.colonyExpansionThreshold = 1;
    Grid grid(5, 5, config);
    Colony colony(Position(2, 2), 10.0);
    colony.initialize(grid, config);
    colony.updateExpansion(grid, 1);

    colony.stepAll(grid, config, config.hoursPerDay);
    colony.stepAll(grid, config, 2 * config.hoursPerDay);

    for (const auto& ant : colony.getMembers())
        EXPECT_EQ(grid.getCell(ant->getPosition()).getType(), CellType::COLONY);
    for (const Position& cell : colony.getColonyCells())
        EXPECT_LE(grid.getOccupancy(cell), 2);
}
