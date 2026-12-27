#include <gtest/gtest.h>
#include "models/grid.hpp"
#include <climits>
#include <set>
#include <stdexcept>
#include <utility>

TEST(GridTests, RejectsInvalidDimensionsBeforeAllocation)
{
    for (int invalid : {-3, -2, 0, 2})
    {
        EXPECT_THROW(Grid(invalid, 3), std::invalid_argument);
        EXPECT_THROW(Grid(3, invalid), std::invalid_argument);
    }
    EXPECT_THROW(Grid(INT_MAX, 2), std::invalid_argument);
    EXPECT_THROW(Grid(2, INT_MAX), std::invalid_argument);
}

TEST(GridTests, InvalidResizingPreservesDimensionsAndCells)
{
    Grid grid(3, 3);
    Cell food(CellType::FOOD);
    food.addFoodAmount(42.0);
    food.setPheromoneLevel(7.0);
    food.setExplore();
    grid.setCell(Position(2, 2), food);

    for (int invalid : {-3, -2, 0, 2})
    {
        EXPECT_THROW(grid.setWidth(invalid), std::invalid_argument);
        EXPECT_THROW(grid.setHeight(invalid), std::invalid_argument);
        EXPECT_EQ(grid.getWidth(), 3);
        EXPECT_EQ(grid.getHeight(), 3);
        const Cell& retained = grid.getCell(Position(2, 2));
        EXPECT_EQ(retained.getType(), CellType::FOOD);
        EXPECT_DOUBLE_EQ(retained.getFoodAmount(), 42.0);
        EXPECT_DOUBLE_EQ(retained.getPheromoneLevel(), 7.0);
        EXPECT_TRUE(retained.isExplored());
    }

    grid.setWidth(5);
    grid.setHeight(5);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(2, 2)).getFoodAmount(), 42.0);
    EXPECT_EQ(grid.getCell(Position(4, 4)).getType(), CellType::EMPTY);
    grid.setWidth(1);
    grid.setHeight(1);
    EXPECT_EQ(grid.getWidth(), 1);
    EXPECT_EQ(grid.getHeight(), 1);
    EXPECT_THROW(grid.getCell(Position(2, 2)), std::out_of_range);
}

TEST(GridTests, NeighborsAreExactlyTheBoundedFourNeighborhood)
{
    const Grid grid(3, 3);
    for (int y = 0; y < 3; ++y)
        for (int x = 0; x < 3; ++x)
        {
            std::set<std::pair<int, int>> expected;
            if (x > 0) expected.emplace(x - 1, y);
            if (x < 2) expected.emplace(x + 1, y);
            if (y > 0) expected.emplace(x, y - 1);
            if (y < 2) expected.emplace(x, y + 1);
            const auto neighbors = grid.getNeighbors(Position(x, y));
            std::set<std::pair<int, int>> actual;
            for (const Position& neighbor : neighbors)
                actual.emplace(neighbor.getX(), neighbor.getY());
            EXPECT_EQ(actual, expected);
            EXPECT_EQ(neighbors.size(), expected.size());
        }
    EXPECT_EQ(Grid(1, 1).getNeighbors(Position(0, 0)).size(), 0u);
    EXPECT_EQ(grid.getNeighbors(Position(-1, 0)).size(), 0u);
}

TEST(GridTests, CapacitiesUseTheConfiguredLimits)
{
    SimulationConfig config;
    config.maxCellCapacity = 3;
    config.maxColonyCellCapacity = 7;
    Grid grid(3, 3, config);
    for (CellType type : {CellType::EMPTY, CellType::FOOD, CellType::COLONY, CellType::OBSTACLE})
    {
        const Position pos(1, 1);
        grid.setCell(pos, Cell(type));
        const int expected = type == CellType::OBSTACLE ? 0 : (type == CellType::COLONY ? 7 : 3);
        EXPECT_EQ(grid.getCellCapacity(pos), expected);
        EXPECT_TRUE(grid.canOccupy(pos, expected));
        EXPECT_FALSE(grid.canOccupy(pos, expected + 1));
        EXPECT_FALSE(grid.canOccupy(pos, -1));
        if (expected > 0) {
            EXPECT_TRUE(grid.canOccupy(pos, expected - 1));
        }
    }
}

TEST(GridTests, DiffusionExcludesObstaclesAndRedistributesTheirShare)
{
    SimulationConfig config;
    config.evaporationRate = 0.2;
    config.diffusionRate = 0.5;
    Grid grid(3, 3, config);
    for (const Position& pos : {Position(0, 1), Position(1, 0)})
    {
        Cell obstacle(CellType::OBSTACLE);
        obstacle.setPheromoneLevel(50.0);
        grid.setCell(pos, obstacle);
    }
    grid.getCell(Position(1, 1)).setPheromoneLevel(100.0);
    grid.updatePheromones();

    EXPECT_DOUBLE_EQ(grid.getCell(Position(1, 1)).getPheromoneLevel(), 40.0);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(2, 1)).getPheromoneLevel(), 20.0);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(1, 2)).getPheromoneLevel(), 20.0);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(0, 1)).getPheromoneLevel(), 0.0);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(1, 0)).getPheromoneLevel(), 0.0);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(0, 0)).getPheromoneLevel(), 0.0);

    Grid isolated(1, 1, config);
    isolated.getCell(Position(0, 0)).setPheromoneLevel(100.0);
    isolated.updatePheromones();
    EXPECT_DOUBLE_EQ(isolated.getCell(Position(0, 0)).getPheromoneLevel(), 80.0);

    grid.setCell(Position(2, 1), Cell(CellType::OBSTACLE));
    grid.setCell(Position(1, 2), Cell(CellType::OBSTACLE));
    grid.updatePheromones();
    EXPECT_DOUBLE_EQ(grid.getCell(Position(1, 1)).getPheromoneLevel(), 32.0);
}

TEST(GridTests, DiffusionSaturatesAfterSummingAllContributions)
{
    SimulationConfig config;
    config.pheromoneSaturation = 100.0;
    config.evaporationRate = 0.0;
    config.diffusionRate = 1.0;
    Grid grid(3, 1, config);
    for (int x = 0; x < 3; ++x)
        grid.getCell(Position(x, 0)).setPheromoneLevel(80.0, config.pheromoneSaturation);
    grid.updatePheromones();
    EXPECT_DOUBLE_EQ(grid.getCell(Position(0, 0)).getPheromoneLevel(), 40.0);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(1, 0)).getPheromoneLevel(), 100.0);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(2, 0)).getPheromoneLevel(), 40.0);

    grid.setWidth(5);
    grid.setHeight(3);
    grid.updatePheromones();
    EXPECT_DOUBLE_EQ(grid.getCell(Position(4, 2)).getPheromoneLevel(), 0.0);
    grid.setWidth(1);
    grid.setHeight(1);
    const double retained = grid.getCell(Position(0, 0)).getPheromoneLevel();
    grid.updatePheromones();
    EXPECT_DOUBLE_EQ(grid.getCell(Position(0, 0)).getPheromoneLevel(), retained);
}

TEST(GridTests, DisabledDiffusionStillEvaporatesAndSaturates)
{
    SimulationConfig config;
    config.pheromoneSaturation = 50.0;
    config.evaporationRate = 0.2;
    config.diffusionRate = 0.0;
    Grid grid(3, 1, config);
    grid.getCell(Position(0, 0)).setPheromoneLevel(100.0);
    Cell obstacle(CellType::OBSTACLE);
    obstacle.setPheromoneLevel(10.0);
    grid.setCell(Position(2, 0), obstacle);
    grid.updatePheromones();
    EXPECT_DOUBLE_EQ(grid.getCell(Position(0, 0)).getPheromoneLevel(), 50.0);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(1, 0)).getPheromoneLevel(), 0.0);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(2, 0)).getPheromoneLevel(), 0.0);
}

TEST(GridTests, InvalidCapacityAndPheromoneParametersAreRejected)
{
    SimulationConfig config;
    config.maxCellCapacity = 0;
    EXPECT_THROW(Grid(3, 3, config), std::invalid_argument);
    config.maxCellCapacity = 12;
    config.maxColonyCellCapacity = -1;
    EXPECT_THROW(Grid(3, 3, config), std::invalid_argument);
    config.maxColonyCellCapacity = 100;
    config.pheromoneSaturation = 0;
    EXPECT_THROW(Grid(3, 3, config), std::invalid_argument);
    config.pheromoneSaturation = 1000;
    config.evaporationRate = -0.1;
    EXPECT_THROW(Grid(3, 3, config), std::invalid_argument);
    config.evaporationRate = 0.05;
    config.diffusionRate = 1.1;
    EXPECT_THROW(Grid(3, 3, config), std::invalid_argument);
}

TEST(GridTests, GridConstructorTests)
{
    const Grid grid(5, 3);

    EXPECT_EQ(grid.getWidth(), 5);
    EXPECT_EQ(grid.getHeight(), 3);
}

TEST(GridTests, GridGetterSetterTests)
{
    Grid grid(3, 3);

    grid.setWidth(9);
    EXPECT_EQ(grid.getWidth(), 9);

    grid.setHeight(7);
    EXPECT_EQ(grid.getHeight(), 7);
}

TEST(GridTests, GridGetCellTests)
{
    const Grid grid(5, 5);

    const Cell &cell = grid.getCell(Position(2, 3));
    EXPECT_EQ(cell.getType(), CellType::EMPTY);
    EXPECT_DOUBLE_EQ(cell.getFoodAmount(), 0.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 0.0);
    EXPECT_FALSE(cell.isExplored());
}

TEST(GridTests, GridSetCellTests)
{
    Grid grid(5, 5);
    Cell foodCell(CellType::FOOD);
    foodCell.addFoodAmount(42.0);

    grid.setCell(Position(1, 1), foodCell);

    const Cell &retrieved = grid.getCell(Position(1, 1));
    EXPECT_EQ(retrieved.getType(), CellType::FOOD);
    EXPECT_DOUBLE_EQ(retrieved.getFoodAmount(), 42.0);
}

TEST(GridTests, GridIsValidPositionTests)
{
    const Grid grid(5, 3);

    EXPECT_TRUE(grid.isValidPosition(Position(0, 0)));
    EXPECT_TRUE(grid.isValidPosition(Position(4, 2)));
    EXPECT_TRUE(grid.isValidPosition(Position(2, 1)));

    EXPECT_FALSE(grid.isValidPosition(Position(5, 0)));
    EXPECT_FALSE(grid.isValidPosition(Position(0, 3)));
    EXPECT_FALSE(grid.isValidPosition(Position(-1, 0)));
    EXPECT_FALSE(grid.isValidPosition(Position(0, -1)));
}

TEST(GridTests, GridOutOfBoundsThrowsTests)
{
    Grid grid(3, 3);

    EXPECT_THROW(grid.getCell(Position(5, 5)), std::out_of_range);
    EXPECT_THROW(grid.getCell(Position(-1, 0)), std::out_of_range);
    EXPECT_THROW(grid.setCell(Position(3, 0), Cell()), std::out_of_range);
}

TEST(GridTests, GridUpdatePheromonesTests)
{
    SimulationConfig config;
    config.evaporationRate = 0.2;
    config.diffusionRate = 0.5;
    Grid grid(3, 3, config);
    grid.getCell(Position(1, 1)).setPheromoneLevel(100.0);

    grid.updatePheromones();

    EXPECT_DOUBLE_EQ(grid.getCell(Position(1, 1)).getPheromoneLevel(), 40.0);
    for (const Position& neighbor : grid.getNeighbors(Position(1, 1)))
        EXPECT_DOUBLE_EQ(grid.getCell(neighbor).getPheromoneLevel(), 10.0);
    for (const Position& corner : {Position(0, 0), Position(2, 0), Position(0, 2), Position(2, 2)})
        EXPECT_DOUBLE_EQ(grid.getCell(corner).getPheromoneLevel(), 0.0);

    grid.updatePheromones();
    EXPECT_NEAR(grid.getCell(Position(1, 1)).getPheromoneLevel(), 64.0 / 3.0, 1e-12);
    EXPECT_NEAR(grid.getCell(Position(0, 0)).getPheromoneLevel(), 8.0 / 3.0, 1e-12);
}

TEST(GridTests, OccupancyRespectsCellCapacities)
{
    SimulationConfig config;
    config.maxCellCapacity = 2;
    config.maxColonyCellCapacity = 3;
    Grid grid(3, 3, config);
    const Position empty(0, 0);
    const Position nest(1, 1);
    const Position obstacle(2, 2);
    grid.setCell(nest, Cell(CellType::COLONY));
    grid.setCell(obstacle, Cell(CellType::OBSTACLE));

    EXPECT_FALSE(grid.hasRoom(obstacle));
    EXPECT_FALSE(grid.hasRoom(Position(-1, 0)));
    for (int count = 0; count < 2; ++count)
    {
        EXPECT_TRUE(grid.hasRoom(empty));
        grid.addOccupant(empty);
    }
    EXPECT_FALSE(grid.hasRoom(empty));
    for (int count = 0; count < 3; ++count)
        grid.addOccupant(nest);
    EXPECT_FALSE(grid.hasRoom(nest));
    EXPECT_EQ(grid.getOccupancy(nest), 3);

    grid.removeOccupant(empty);
    EXPECT_TRUE(grid.hasRoom(empty));
    grid.clearOccupancy();
    EXPECT_EQ(grid.getOccupancy(nest), 0);
    grid.removeOccupant(nest);
    EXPECT_EQ(grid.getOccupancy(nest), 0);
    EXPECT_THROW(grid.addOccupant(Position(3, 0)), std::out_of_range);
}

TEST(GridTests, NegligiblePheromonesAreCleared)
{
    SimulationConfig config;
    config.diffusionRate = 0.0;
    Grid grid(3, 1, config);
    grid.getCell(Position(0, 0)).setPheromoneLevel(1.0e-6);
    grid.getCell(Position(1, 0)).setPheromoneLevel(1.0);
    grid.updatePheromones();
    EXPECT_DOUBLE_EQ(grid.getCell(Position(0, 0)).getPheromoneLevel(), 0.0);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(1, 0)).getPheromoneLevel(), 0.95);

    config.diffusionRate = 0.5;
    Grid diffusing(3, 1, config);
    diffusing.getCell(Position(0, 0)).setPheromoneLevel(1.5e-6);
    diffusing.updatePheromones();
    EXPECT_DOUBLE_EQ(diffusing.getCell(Position(0, 0)).getPheromoneLevel(), 0.0);
    EXPECT_DOUBLE_EQ(diffusing.getCell(Position(1, 0)).getPheromoneLevel(), 0.0);
}

TEST(GridTests, PositionsAreOrderedRowByRow)
{
    std::set<Position> positions{Position(2, 1), Position(0, 1), Position(5, 0)};
    const std::vector<Position> expected{Position(5, 0), Position(0, 1), Position(2, 1)};
    EXPECT_EQ(std::vector<Position>(positions.begin(), positions.end()), expected);
    EXPECT_FALSE(Position(1, 1) < Position(1, 1));
}

TEST(GridTests, TrafficCountsPassagesAndKeepsTheMaximum)
{
    Grid grid(3, 3);
    EXPECT_EQ(grid.getMaxTraffic(), 0);
    grid.recordPassage(Position(1, 1));
    grid.recordPassage(Position(1, 1));
    grid.recordPassage(Position(0, 2));
    EXPECT_EQ(grid.getTraffic(Position(1, 1)), 2);
    EXPECT_EQ(grid.getTraffic(Position(0, 2)), 1);
    EXPECT_EQ(grid.getTraffic(Position(2, 2)), 0);
    EXPECT_EQ(grid.getMaxTraffic(), 2);
    EXPECT_THROW(grid.recordPassage(Position(3, 3)), std::out_of_range);

    grid.setWidth(5);
    EXPECT_EQ(grid.getMaxTraffic(), 0);
    EXPECT_EQ(grid.getTraffic(Position(1, 1)), 0);
}
