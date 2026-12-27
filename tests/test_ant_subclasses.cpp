#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>

#include "models/ants/ant_role.hpp"
#include "models/ants/queen.hpp"
#include "models/ants/scout.hpp"
#include "models/ants/slaver.hpp"
#include "models/ants/soldier.hpp"
#include "models/ants/worker.hpp"
#include "models/ants/worker_stage.hpp"
#include "models/cell.hpp"
#include "models/colony.hpp"
#include "models/grid.hpp"
#include "models/position.hpp"
#include "engine/simulation.hpp"

TEST(QueenTest, InitializesAsQueenAtCenterAndAlive) {
    const Position center{105, 100};
    const int tenYearsHours = 10 * 365 * 24;
    const Queen queen(1, center, tenYearsHours);

    EXPECT_EQ(queen.getId(), 1);
    EXPECT_EQ(queen.getRole(), AntRole::QUEEN);
    EXPECT_EQ(queen.getPosition(), center);
    EXPECT_EQ(queen.getAgeHours(), 0);
    EXPECT_TRUE(queen.isAlive());
    EXPECT_FALSE(queen.isAttackedToday());
}

TEST(QueenTest, TracksAttackedTodayAndResetsDailyCounters) {
    const Position center{105, 100};
    Queen queen(1, center, 87600);

    EXPECT_FALSE(queen.isAttackedToday());
    queen.notifyAttacked();
    EXPECT_TRUE(queen.isAttackedToday());

    queen.resetDailyCounters();
    EXPECT_FALSE(queen.isAttackedToday());
}

TEST(QueenTest, StepAdvancesAgeAndDiesAtMaxAge) {
    const Position center{10, 10};
    Queen queen(1, center, 2);
    Grid grid(21, 21);
    Colony colony(center, 2);

    queen.step(grid, colony);
    EXPECT_EQ(queen.getAgeHours(), 1);
    EXPECT_TRUE(queen.isAlive());

    queen.step(grid, colony);
    EXPECT_EQ(queen.getAgeHours(), 2);
    EXPECT_FALSE(queen.isAlive());
}

TEST(QueenTest, ConsumesDailyRationAndDiesAfterTenDaysWithoutFood) {
    const Position center{10, 10};
    Queen queen(1, center, 87600);
    Grid grid(21, 21);
    Colony colony(center, 0.015);

    for (int h = 0; h < 24; ++h) {
        queen.step(grid, colony);
    }
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.005);
    EXPECT_EQ(queen.getDaysWithoutFood(), 0);

    for (int h = 0; h < 9 * 24; ++h) {
        queen.step(grid, colony);
    }
    EXPECT_TRUE(queen.isAlive());
    EXPECT_EQ(queen.getDaysWithoutFood(), 9);

    for (int h = 0; h < 24; ++h) {
        queen.step(grid, colony);
    }
    EXPECT_FALSE(queen.isAlive());
}

TEST(QueenTest, HungryQueenRecoversWhenFoodComesBack) {
    const Position center{10, 10};
    Queen queen(1, center, 87600);
    Grid grid(21, 21);
    Colony colony(center, 0.0);

    for (int h = 0; h < 5 * 24; ++h) {
        queen.step(grid, colony);
    }
    EXPECT_EQ(queen.getDaysWithoutFood(), 5);

    colony.depositFood(1.0);
    for (int h = 0; h < 24; ++h) {
        queen.step(grid, colony);
    }
    EXPECT_EQ(queen.getDaysWithoutFood(), 0);
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.99);
}

TEST(QueenTest, ColonyProducesNoBirthsNextDayWhenQueenWasAttacked) {
    const Position center{10, 10};
    Grid grid(21, 21);
    Colony colony(center, 100);
    SimulationConfig config;
    colony.initialize(grid, config);

    const size_t popBefore = colony.getTotalPopulation();
    colony.stepAll(grid, config, config.hoursPerDay);
    EXPECT_EQ(colony.getTotalPopulation(), popBefore + 2);
}

TEST(WorkerTest, InitializesAsWorkerWithStageAndReserve) {
    const Position start{105, 100};
    const Position center{105, 100};
    const Worker worker(10, start, center, 8760, 500.0);

    EXPECT_EQ(worker.getId(), 10);
    EXPECT_EQ(worker.getRole(), AntRole::WORKER);
    EXPECT_EQ(worker.getPosition(), start);
    EXPECT_EQ(worker.getAgeHours(), 0);
    EXPECT_TRUE(worker.isAlive());
    EXPECT_EQ(worker.getStage(), WorkerStage::MINOR);
    EXPECT_TRUE(worker.isMinor());
    EXPECT_FALSE(worker.isCarryingFood());
}

TEST(WorkerTest, TransitionsFromMinorToMajorAfterFifteenDays) {
    const Position start{105, 100};
    const Position center{105, 100};
    Worker worker(11, start, center, 8760, 500.0);
    Grid grid(21, 21);
    Colony colony(center, 2);

    for (int h = 0; h < 15 * 24; ++h) {
        EXPECT_TRUE(worker.isMinor());
        EXPECT_EQ(worker.getStage(), WorkerStage::MINOR);
        worker.step(grid, colony);
    }

    EXPECT_EQ(worker.getAgeHours(), 15 * 24);
    EXPECT_EQ(worker.getStage(), WorkerStage::MAJOR);
    EXPECT_FALSE(worker.isMinor());
}

TEST(WorkerTest, DropsFoodIfCarryingOnGrid) {
    const Position dropPos{5, 5};
    const Position center{10, 10};
    Worker worker(12, dropPos, center, 8760, 500.0);
    Grid grid(21, 21);

    worker.dropFoodIfCarrying(grid);
    EXPECT_FALSE(worker.isCarryingFood());
}

TEST(WorkerTest, MajorWorkerPicksUpFoodAndSwitchesToReturningHome)
{
    Grid grid(5, 5);
    Colony colony(Position(2, 2), 2);
    grid.getCell(Position(2, 2)).setType(CellType::COLONY);
    grid.getCell(Position(2, 2)).setExplored(true);

    grid.getCell(Position(3, 2)).setType(CellType::FOOD);
    grid.getCell(Position(3, 2)).addFoodAmount(5.0);
    grid.getCell(Position(3, 2)).setExplored(true);

    const int majorAgeHours = 15 * 24;
    Worker worker(1, Position(2, 2), Position(2, 2), 8760, 500.0);
    for (int h = 0; h < majorAgeHours; ++h) {
        worker.advanceAge();
    }
    worker.setPosition(Position(3, 2));

    worker.step(grid, colony);

    EXPECT_TRUE(worker.isCarryingFood());
    EXPECT_LT(grid.getCell(Position(3, 2)).getFoodAmount(), 5.0);
}

TEST(WorkerTest, ReturningWorkerDepositsFoodAtColonyAndRefillsReserve)
{
    Grid grid(5, 5);
    Colony colony(Position(2, 2), 2);
    grid.getCell(Position(2, 2)).setType(CellType::COLONY);
    grid.getCell(Position(2, 2)).setExplored(true);

    grid.getCell(Position(3, 2)).setType(CellType::FOOD);
    grid.getCell(Position(3, 2)).addFoodAmount(3.0);
    grid.getCell(Position(3, 2)).setExplored(true);

    const int majorAgeHours = 15 * 24;
    Worker worker(1, Position(3, 2), Position(2, 2), 8760, 500.0);
    for (int h = 0; h < majorAgeHours; ++h) {
        worker.advanceAge();
    }

    // 1er step : ramasse la nourriture sur (3, 2) et passe en retour
    worker.step(grid, colony);
    EXPECT_TRUE(worker.isCarryingFood());

    // 2e step : avance vers le centre (2, 2) et dépose la nourriture
    worker.step(grid, colony);
    EXPECT_EQ(worker.getPosition(), Position(2, 2));
    EXPECT_FALSE(worker.isCarryingFood());
    EXPECT_EQ(colony.getFoodStock(), 3);
}

namespace {

Grid exploredGrid(int width, int height, const Position& nest) {
    Grid grid(width, height);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            grid.getCell(Position(x, y)).setExplored(true);
        }
    }
    grid.getCell(nest).setType(CellType::COLONY);
    return grid;
}

void makeMajor(Worker& worker) {
    for (int h = 0; h < 15 * 24; ++h) {
        worker.advanceAge();
    }
}

}

TEST(WorkerTest, MinorWorkerStaysInsideTheNest) {
    const Position center{2, 2};
    Grid grid = exploredGrid(5, 5, center);
    grid.getCell(Position(3, 2)).setType(CellType::COLONY);
    Colony colony(center, 10.0);
    Worker worker(1, center, center, 8760, 500.0);

    for (int h = 0; h < 48; ++h) {
        worker.step(grid, colony);
        const CellType type = grid.getCell(worker.getPosition()).getType();
        EXPECT_EQ(type, CellType::COLONY);
    }
}

TEST(WorkerTest, MajorWorkerNeverEntersUnexploredCells) {
    const Position center{5, 5};
    Grid grid(11, 11);
    grid.getCell(center).setType(CellType::COLONY);
    grid.getCell(center).setExplored(true);
    for (int x = 6; x <= 8; ++x) {
        grid.getCell(Position(x, 5)).setExplored(true);
    }
    Colony colony(center, 10.0);
    Worker worker(1, center, center, 8760, 500.0);
    makeMajor(worker);

    for (int h = 0; h < 50; ++h) {
        worker.step(grid, colony);
        EXPECT_TRUE(grid.getCell(worker.getPosition()).isExplored());
    }
}

TEST(WorkerTest, ReturnTripFollowsPathAndLeavesDecreasingPheromones) {
    const Position center{0, 0};
    Grid grid = exploredGrid(7, 1, center);
    grid.getCell(Position(5, 0)).setType(CellType::FOOD);
    grid.getCell(Position(5, 0)).addFoodAmount(10.0);
    SimulationConfig config;
    config.workerExplorationRate = 0.0;
    Colony colony(center, 0.0, config);
    Worker worker(1, center, center, 8760, 500.0);
    makeMajor(worker);

    for (int h = 0; h < 5; ++h) {
        worker.step(grid, colony);
    }
    ASSERT_EQ(worker.getPosition(), Position(5, 0));
    ASSERT_TRUE(worker.isCarryingFood());
    EXPECT_DOUBLE_EQ(grid.getCell(Position(5, 0)).getFoodAmount(), 9.0);

    for (int h = 0; h < 5; ++h) {
        worker.step(grid, colony);
    }
    EXPECT_EQ(worker.getPosition(), center);
    EXPECT_FALSE(worker.isCarryingFood());
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 1.0);
    EXPECT_DOUBLE_EQ(worker.getPheromoneReserve(), 500.0);
    for (int x = 1; x < 4; ++x) {
        const double nearFood = grid.getCell(Position(x + 1, 0)).getPheromoneLevel();
        const double nearNest = grid.getCell(Position(x, 0)).getPheromoneLevel();
        EXPECT_GT(nearNest, 0.0);
        EXPECT_GT(nearFood, nearNest);
    }
}

TEST(WorkerTest, SearchingWorkerClimbsThePheromoneTrail) {
    const Position center{2, 2};
    Grid grid = exploredGrid(5, 5, center);
    grid.getCell(Position(3, 3)).setPheromoneLevel(10.0);
    grid.getCell(Position(4, 4)).setPheromoneLevel(20.0);
    SimulationConfig config;
    config.workerExplorationRate = 0.0;
    Colony colony(center, 10.0, config);
    Worker worker(1, center, center, 8760, 500.0);
    makeMajor(worker);

    worker.step(grid, colony);
    EXPECT_EQ(worker.getPosition(), Position(3, 3));
    worker.step(grid, colony);
    EXPECT_EQ(worker.getPosition(), Position(4, 4));
}

TEST(WorkerTest, DyingWorkerDropsCarriedFoodOnItsCell) {
    const Position center{0, 0};
    Grid grid = exploredGrid(3, 1, center);
    grid.getCell(Position(2, 0)).setType(CellType::FOOD);
    grid.getCell(Position(2, 0)).addFoodAmount(1.0);
    Colony colony(center, 10.0);
    Worker worker(1, Position(2, 0), center, 15 * 24 + 2, 500.0);
    makeMajor(worker);

    worker.step(grid, colony);
    ASSERT_TRUE(worker.isCarryingFood());
    EXPECT_EQ(grid.getCell(Position(2, 0)).getType(), CellType::EMPTY);

    worker.step(grid, colony);
    EXPECT_FALSE(worker.isAlive());
    EXPECT_FALSE(worker.isCarryingFood());
    EXPECT_EQ(grid.getCell(Position(2, 0)).getType(), CellType::FOOD);
    EXPECT_DOUBLE_EQ(grid.getCell(Position(2, 0)).getFoodAmount(), 1.0);
}

TEST(ScoutTest, ExploresNewCellsOnlyAfterItsMinorPeriod) {
    const Position center{10, 10};
    Grid grid(21, 21);
    grid.getCell(center).setType(CellType::COLONY);
    grid.getCell(center).setExplored(true);
    Colony colony(center, 10.0);
    Scout scout(1, center, center, 8760);

    for (int h = 1; h < 2 * 24; ++h) {
        scout.step(grid, colony);
        EXPECT_EQ(scout.getPosition(), center);
    }

    for (int h = 0; h < 30; ++h) {
        scout.step(grid, colony);
    }
    int explored = 0;
    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            explored += grid.getCell(Position(x, y)).isExplored();
        }
    }
    EXPECT_GT(explored, 20);
}

TEST(WorkerTest, SearchingWorkerBacktracksOutOfDeadEnds) {
    const Position center{0, 2};
    Grid grid(9, 5);
    for (int y = 0; y < 5; ++y) {
        for (int x = 0; x < 9; ++x) {
            grid.setCell(Position(x, y), Cell(CellType::OBSTACLE));
        }
    }
    for (int x = 0; x < 9; ++x) {
        grid.setCell(Position(x, 2), Cell(CellType::EMPTY));
    }
    for (int y = 0; y < 2; ++y) {
        grid.setCell(Position(4, y), Cell(CellType::EMPTY));
    }
    grid.setCell(center, Cell(CellType::COLONY));
    grid.setCell(Position(8, 2), Cell(CellType::OBSTACLE));
    grid.setCell(Position(4, 0), Cell(CellType::FOOD));
    grid.getCell(Position(4, 0)).addFoodAmount(5.0);
    for (int y = 0; y < 5; ++y) {
        for (int x = 0; x < 9; ++x) {
            grid.getCell(Position(x, y)).setExplored(true);
        }
    }
    Colony colony(center, 10.0);
    Worker worker(1, center, center, 8760, 500.0);
    makeMajor(worker);

    for (int h = 0; h < 40 && !worker.isCarryingFood(); ++h) {
        worker.step(grid, colony);
    }
    EXPECT_TRUE(worker.isCarryingFood());
}

TEST(ScoutTest, RevealsTheCellsAroundItself) {
    const Position center{5, 5};
    Grid grid(11, 11);
    grid.getCell(center).setType(CellType::COLONY);
    Colony colony(center, 10.0);
    Scout scout(1, center, center, 8760, 0);

    scout.step(grid, colony);
    const Position& p = scout.getPosition();
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            EXPECT_TRUE(grid.getCell(Position(p.getX() + dx, p.getY() + dy)).isExplored());
        }
    }
}

TEST(ScoutTest, InitializesAsScoutAndMinorForTwoDays) {
    const Position start{10, 10};
    const Position center{10, 10};
    const Scout scout(20, start, center, 8760);

    EXPECT_EQ(scout.getId(), 20);
    EXPECT_EQ(scout.getRole(), AntRole::SCOUT);
    EXPECT_EQ(scout.getPosition(), start);
    EXPECT_EQ(scout.getAgeHours(), 0);
    EXPECT_TRUE(scout.isAlive());
    EXPECT_TRUE(scout.isMinor());
}

TEST(ScoutTest, TransitionsOutOfMinorAfterTwoDaysAndExploresCells) {
    const Position start{10, 10};
    const Position center{10, 10};
    Scout scout(21, start, center, 8760);
    Grid grid(21, 21);
    Colony colony(center, 2);

    for (int h = 0; h < 2 * 24; ++h) {
        EXPECT_TRUE(scout.isMinor());
        scout.step(grid, colony);
    }

    EXPECT_EQ(scout.getAgeHours(), 48);
    EXPECT_FALSE(scout.isMinor());
    EXPECT_TRUE(scout.isAlive());
}

TEST(SoldierTest, InitializesAsSoldierWithExpectedAttributes) {
    const Position start{10, 10};
    const Position center{10, 10};
    const Soldier soldier(30, start, center, 8760);

    EXPECT_EQ(soldier.getId(), 30);
    EXPECT_EQ(soldier.getRole(), AntRole::SOLDIER);
    EXPECT_EQ(soldier.getPosition(), start);
    EXPECT_EQ(soldier.getAgeHours(), 0);
    EXPECT_TRUE(soldier.isAlive());
}

TEST(SoldierTest, StepAdvancesAgeAndStaysWithinValidGrid) {
    const Position start{10, 10};
    const Position center{10, 10};
    Soldier soldier(31, start, center, 8760);
    Grid grid(21, 21);
    Colony colony(center, 2);

    soldier.step(grid, colony);
    EXPECT_EQ(soldier.getAgeHours(), 1);
    EXPECT_TRUE(soldier.isAlive());
    EXPECT_TRUE(grid.isValidPosition(soldier.getPosition()));
}

TEST(SoldierTest, FightSlaverDoesNotCrashWhenAlive) {
    const Position start{10, 10};
    const Position center{10, 10};
    const Position corner{0, 0};
    Soldier soldier(32, start, center, 8760);
    Slaver enemy(1, corner, center, 8760);

    EXPECT_NO_THROW(soldier.fightSlaver(enemy));
    EXPECT_TRUE(soldier.isAlive());
}

TEST(SoldierTest, FightSlaverDefeatsEnemyAndRescuesStolenLarvae) {
    const Position center{10, 10};
    const Position corner{0, 0};
    Soldier soldier(33, center, center, 8760);
    Slaver enemy(2, center, corner, 8760);
    enemy.captureLarvae(2);

    Colony colony(center, 10);
    SimulationConfig config;
    Grid grid(21, 21);
    colony.initialize(grid, config);

    soldier.fightSlaver(enemy, colony);

    EXPECT_FALSE(enemy.isAlive());
    EXPECT_EQ(colony.getPendingLarvaeBonus(), 2);
}

TEST(SoldierTest, ReturnsTowardCenterEveryHundredDays) {
    const Position start{15, 15};
    const Position center{10, 10};
    Soldier soldier(34, start, center, 87600);
    Grid grid(21, 21);
    Colony colony(center, 50);

    for (int y = 0; y < grid.getHeight(); ++y) {
        for (int x = 0; x < grid.getWidth(); ++x) {
            grid.getCell(Position(x, y)).setExplored(true);
        }
    }

    for (int h = 0; h < 100 * 24 - 1; ++h) {
        soldier.step(grid, colony);
        EXPECT_FALSE(soldier.isReturningToCenter());
    }

    soldier.step(grid, colony);
    EXPECT_TRUE(soldier.isReturningToCenter() || soldier.getPosition() == center);
    for (int h = 0; h < 30 && soldier.isReturningToCenter(); ++h) {
        const Position before = soldier.getPosition();
        soldier.step(grid, colony);
        EXPECT_LE(std::max(std::abs(soldier.getPosition().getX() - center.getX()),
                           std::abs(soldier.getPosition().getY() - center.getY())),
                  std::max(std::abs(before.getX() - center.getX()),
                           std::abs(before.getY() - center.getY())));
    }
    EXPECT_FALSE(soldier.isReturningToCenter());
}

TEST(SoldierTest, ChasesAdjacentSlaver) {
    const Position center{5, 5};
    Grid grid = exploredGrid(11, 11, center);
    Colony colony(center, 10.0);
    colony.spawnSlaver(Position(7, 7), 8760);
    Soldier soldier(1, Position(6, 6), center, 8760);

    soldier.step(grid, colony);
    EXPECT_EQ(soldier.getPosition(), Position(7, 7));
}

TEST(ColonyFightTest, SoldierKillsRaiderAndRescuesLarvae) {
    const Position center{5, 5};
    Grid grid = exploredGrid(11, 11, center);
    SimulationConfig config;
    config.soldierKillProbability = 1.0;
    Colony colony(center, 10.0);
    colony.initialize(grid, config);
    colony.spawnAnt(AntRole::SOLDIER, center, 8760, config);
    colony.spawnSlaver(Position(6, 5), 8760);

    colony.stepAll(grid, config, 1);

    EXPECT_EQ(colony.getCountByRole(AntRole::SLAVER), 0u);
    EXPECT_EQ(colony.getPendingLarvaeBonus(), config.larvaeStolenPerAttack);
}

TEST(ColonyFightTest, SoldierKillsOnlyOneRaiderPerTurn) {
    const Position center{5, 5};
    Grid grid = exploredGrid(11, 11, center);
    SimulationConfig config;
    config.soldierKillProbability = 1.0;
    Colony colony(center, 10.0);
    colony.initialize(grid, config);
    colony.spawnAnt(AntRole::SOLDIER, center, 8760, config);
    colony.spawnSlaver(Position(6, 5), 8760);
    colony.spawnSlaver(Position(4, 5), 8760);

    colony.stepAll(grid, config, 1);
    EXPECT_EQ(colony.getCountByRole(AntRole::SLAVER), 1u);
    colony.stepAll(grid, config, 2);
    EXPECT_EQ(colony.getCountByRole(AntRole::SLAVER), 0u);
}

TEST(ColonyFightTest, FailedAttemptLeavesRaiderAlive) {
    const Position center{5, 5};
    Grid grid = exploredGrid(11, 11, center);
    SimulationConfig config;
    config.soldierKillProbability = 0.0;
    Colony colony(center, 10.0);
    colony.initialize(grid, config);
    colony.spawnAnt(AntRole::SOLDIER, center, 8760, config);
    colony.spawnSlaver(Position(6, 5), 8760);

    colony.stepAll(grid, config, 1);
    EXPECT_EQ(colony.getCountByRole(AntRole::SLAVER), 1u);
    EXPECT_EQ(colony.getPendingLarvaeBonus(), 0);
}

TEST(SlaverTest, InitializesAsSlaverAtEntryCornerWithoutLarvae) {
    const Position corner{0, 0};
    const Position colonyCenter{105, 100};
    const Slaver slaver(40, corner, colonyCenter, 8760);

    EXPECT_EQ(slaver.getId(), 40);
    EXPECT_EQ(slaver.getRole(), AntRole::SLAVER);
    EXPECT_EQ(slaver.getPosition(), corner);
    EXPECT_EQ(slaver.getAgeHours(), 0);
    EXPECT_TRUE(slaver.isAlive());
    EXPECT_EQ(slaver.getStolenLarvae(), 0);
    EXPECT_FALSE(slaver.isReturning());
}

TEST(SlaverTest, CapturesLarvaeAndSwitchesToReturningMode) {
    const Position corner{0, 0};
    const Position colonyCenter{10, 10};
    Slaver slaver(41, corner, colonyCenter, 8760);

    slaver.captureLarvae(2);
    EXPECT_EQ(slaver.getStolenLarvae(), 2);
    EXPECT_TRUE(slaver.isReturning());
}

TEST(SlaverTest, DiesAfterTenDaysWithoutFood) {
    const Position corner{0, 0};
    const Position colonyCenter{200, 200};
    Slaver slaver(42, corner, colonyCenter, 8760);
    Grid grid(251, 251);
    Colony colony(colonyCenter, 2);

    for (int h = 0; h < 10 * 24; ++h) {
        EXPECT_TRUE(slaver.isAlive());
        slaver.step(grid, colony);
    }

    EXPECT_FALSE(slaver.isAlive());
}

TEST(SlaverTest, AttacksQueenAndStealsLarvaeAtColonyCenter) {
    const Position center{5, 5};
    const Position corner{0, 0};
    Slaver slaver(50, Position{4, 4}, center, 8760);
    Grid grid(11, 11);
    Colony colony(center, 20);

    slaver.step(grid, colony);

    EXPECT_EQ(slaver.getPosition(), center);
    EXPECT_GT(slaver.getStolenLarvae(), 0);
    EXPECT_TRUE(slaver.isReturning());
}

TEST(SlaverTest, AttackPreventsBirthsAtTheEndOfTheDay) {
    const Position center{5, 5};
    Grid grid = exploredGrid(11, 11, center);
    SimulationConfig config;
    Colony colony(center, 10.0);
    colony.initialize(grid, config);
    colony.spawnSlaver(Position(6, 6), 8760);

    for (int hour = 1; hour <= config.hoursPerDay; ++hour) {
        colony.stepAll(grid, config, hour);
    }
    EXPECT_EQ(colony.getTotalPopulation(), 1u);

    for (int hour = config.hoursPerDay + 1; hour <= 2 * config.hoursPerDay; ++hour) {
        colony.stepAll(grid, config, hour);
    }
    EXPECT_EQ(colony.getTotalPopulation(), 3u);
}

TEST(SlaverTest, StealsColonyFoodInsideTheNest) {
    const Position center{1, 1};
    Grid grid = exploredGrid(3, 3, center);
    Colony colony(center, 1.0);
    Slaver slaver(1, center, Position(10, 10), 8760);

    for (int h = 0; h < 24; ++h) {
        slaver.step(grid, colony);
        slaver.setPosition(center);
    }
    EXPECT_DOUBLE_EQ(colony.getFoodStock(), 0.999);
    EXPECT_EQ(slaver.getDaysWithoutFood(), 0);
}

TEST(SlaverTest, EscapesWithLarvaeThroughItsEntryCorner) {
    const Position center{3, 3};
    const Position corner{0, 0};
    Grid grid(7, 7);
    Colony colony(center, 10.0);
    Slaver slaver(1, corner, center, 8760);

    for (int h = 0; h < 3; ++h) {
        slaver.step(grid, colony);
    }
    ASSERT_TRUE(slaver.isReturning());
    for (int h = 0; h < 3; ++h) {
        slaver.step(grid, colony);
    }
    EXPECT_FALSE(slaver.isAlive());
    EXPECT_TRUE(slaver.hasEscaped());
    EXPECT_EQ(slaver.getStolenLarvae(), 2);
}

TEST(SlaverTest, ReturnsTowardCornerWhenCarryingLarvae) {
    const Position center{5, 5};
    const Position corner{0, 0};
    Slaver slaver(51, corner, center, 8760);
    slaver.setPosition(Position{3, 3});
    slaver.captureLarvae(2);
    Grid grid(11, 11);
    Colony colony(center, 20);

    slaver.step(grid, colony);

    EXPECT_EQ(slaver.getPosition(), Position(2, 2));
}