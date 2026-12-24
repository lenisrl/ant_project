#include <gtest/gtest.h>
#include "models/cell.hpp"

TEST(CellTests, CellEmptyConstructorTests)
{
    const Cell cell;

    EXPECT_EQ(cell.getType(), CellType::EMPTY);
    EXPECT_DOUBLE_EQ(cell.getFoodAmount(), 0.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 0.0);
    EXPECT_FALSE(cell.isExplored());
}

TEST(CellTests, CellWithSpecificConstructorTests)
{
    const Cell emptyCell(CellType::EMPTY);
    const Cell foodCell(CellType::FOOD);
    const Cell nestCell(CellType::COLONY);
    const Cell obstacleCell(CellType::OBSTACLE);

    EXPECT_EQ(emptyCell.getType(), CellType::EMPTY);
    EXPECT_EQ(foodCell.getType(), CellType::FOOD);
    EXPECT_EQ(nestCell.getType(), CellType::COLONY);
    EXPECT_EQ(obstacleCell.getType(), CellType::OBSTACLE);

    for (const Cell *cell : {&emptyCell, &foodCell, &nestCell, &obstacleCell})
    {
        EXPECT_DOUBLE_EQ(cell->getFoodAmount(), 0.0);
        EXPECT_DOUBLE_EQ(cell->getPheromoneLevel(), 0.0);
        EXPECT_FALSE(cell->isExplored());
    }
}

TEST(CellTests, CellFoodTests)
{
    Cell cell(CellType::EMPTY);

    EXPECT_DOUBLE_EQ(cell.getFoodAmount(), 0.0);

    cell.addFoodAmount(20);
    EXPECT_DOUBLE_EQ(cell.getFoodAmount(), 20.0);

    cell.removeFoodAmount(10);
    EXPECT_DOUBLE_EQ(cell.getFoodAmount(), 10.0);
}

TEST(CellTests, CellPheromoneTests)
{
    Cell cell(CellType::EMPTY);

    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 0.0);

    cell.setPheromoneLevel(5.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 5.0);

    cell.setPheromoneLevel(10.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 10.0);
}

TEST(CellTests, PheromoneSaturationAndLowerBound)
{
    Cell cell;
    cell.setPheromoneLevel(1500.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 1000.0);
    cell.setPheromoneLevel(200.0, 75.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 75.0);
    cell.setPheromoneLevel(1500.0, 2000.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 1500.0);
    cell.setPheromoneLevel(-10.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 0.0);
    cell.setPheromoneLevel(10.0, 0.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 0.0);
}

TEST(CellTests, EvaporationUsesTheRequestedRate)
{
    Cell cell;
    cell.setPheromoneLevel(100.0);
    cell.evaporate();
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 95.0);
    cell.evaporate(0.2);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 76.0);
    cell.evaporate(0.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 76.0);
    cell.evaporate(1.0);
    EXPECT_DOUBLE_EQ(cell.getPheromoneLevel(), 0.0);
}

TEST(CellTests, CellExplorationTests)
{
    Cell cell(CellType::EMPTY);

    EXPECT_FALSE(cell.isExplored());

    cell.setExplore();
    EXPECT_TRUE(cell.isExplored());
}
TEST(CellTests, TakeFoodEmptiesExhaustedStocks)
{
    Cell cell(CellType::FOOD);
    cell.addFoodAmount(1.5);

    EXPECT_DOUBLE_EQ(cell.takeFood(1.0), 1.0);
    EXPECT_EQ(cell.getType(), CellType::FOOD);
    EXPECT_DOUBLE_EQ(cell.takeFood(1.0), 0.5);
    EXPECT_DOUBLE_EQ(cell.getFoodAmount(), 0.0);
    EXPECT_EQ(cell.getType(), CellType::EMPTY);
    EXPECT_DOUBLE_EQ(cell.takeFood(1.0), 0.0);
}

TEST(CellTests, DropFoodTurnsEmptyCellsIntoFood)
{
    Cell empty;
    empty.dropFood(1.0);
    EXPECT_EQ(empty.getType(), CellType::FOOD);
    EXPECT_DOUBLE_EQ(empty.getFoodAmount(), 1.0);

    Cell nest(CellType::COLONY);
    nest.dropFood(1.0);
    EXPECT_EQ(nest.getType(), CellType::COLONY);
    EXPECT_DOUBLE_EQ(nest.getFoodAmount(), 1.0);

    Cell untouched;
    untouched.dropFood(0.0);
    EXPECT_EQ(untouched.getType(), CellType::EMPTY);
}
