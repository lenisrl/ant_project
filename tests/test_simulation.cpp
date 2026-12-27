#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "engine/simulation.hpp"
#include "ui/renderer.hpp"

namespace {

std::string readAllFile(const std::string& path) {
    std::ifstream ifs(path);
    std::ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

class CustomViewer : public IViewer {
public:
    void render(const Grid&, const Colony&, int) override {
        ++renderCount;
        if (stopAfterRenders > 0 && renderCount >= stopAfterRenders) {
            open = false;
        }
    }

    bool isOpen() const override {
        return open;
    }

    int getStepsPerFrame() const override {
        return renderCount < pausedRenders ? 0 : stepsPerFrame;
    }

    int renderCount = 0;
    int stopAfterRenders = 0;
    int pausedRenders = 0;
    int stepsPerFrame = 1;
    bool open = true;
};

}

TEST(EvolutionLoggerTest, CreatesFileWithHeaderAndLogsGridMetrics) {
    const std::string logPath = "build/test_evolution_logger.txt";
    std::remove(logPath.c_str());

    {
        EvolutionLogger logger(logPath);
        logger.writeHeader();
        logger.logStep(24, 0, 0.0, 0.0);
    }

    const std::string content = readAllFile(logPath);
    EXPECT_NE(content.find("# hour day"), std::string::npos);
    EXPECT_NE(content.find("\n24 1 "), std::string::npos);

    std::remove(logPath.c_str());
}

TEST(EvolutionLoggerTest, ThrowsWhenLogFileCannotBeOpened) {
    EXPECT_THROW(EvolutionLogger("/nonexistent_dir_ant_project/evolution.txt"), std::runtime_error);
}

TEST(ConsoleViewerTest, IsOpenByDefaultAndRespectsPeriod) {
    ConsoleViewer viewer(24);
    const Grid grid(5, 5);
    const Colony colony(Position(2, 2), 2.0);

    EXPECT_TRUE(viewer.isOpen());
    EXPECT_NO_THROW(viewer.render(grid, colony, 12));
    EXPECT_NO_THROW(viewer.render(grid, colony, 24));
}

TEST(SimulatorTest, StepHourAdvancesTimeAndLogs) {
    const std::string logPath = "build/test_sim_step.txt";
    std::remove(logPath.c_str());

    {
        SimulationConfig cfg;
        cfg.gridWidth = 5;
        cfg.gridHeight = 5;
        cfg.obstacleCoverage = 0.0;
        cfg.smallFoodCoverage = 0.0;
        cfg.largeFoodStockCount = 0;

        Simulator sim(cfg, logPath);
        EXPECT_EQ(sim.getCurrentHour(), 0);

        sim.stepHour();
        sim.stepHour();
        EXPECT_EQ(sim.getCurrentHour(), 2);
    }

    const std::string content = readAllFile(logPath);
    EXPECT_NE(content.find("# hour day population food_stock total_pheromones minor_workers"), std::string::npos);
    EXPECT_NE(content.find("carrying_workers\n0 0 1 2 0 "), std::string::npos);
    EXPECT_NE(content.find("\n1 0 "), std::string::npos);
    EXPECT_NE(content.find("\n2 0 "), std::string::npos);

    std::remove(logPath.c_str());
}

TEST(SimulatorTest, QueenInitialStateAndLifespanUseConfiguredHours) {
    const std::string logPath = "build/test_sim_queen.txt";
    SimulationConfig cfg;
    cfg.gridWidth = 1;
    cfg.gridHeight = 1;
    cfg.obstacleCoverage = 0;
    cfg.smallFoodCoverage = 0;
    cfg.largeFoodStockCount = 0;
    cfg.queenLifespanYears = 1;
    cfg.daysPerYear = 1;
    cfg.hoursPerDay = 2;
    cfg.seed = 0;
    {
        Simulator sim(cfg, logPath);
        const Colony& colony = sim.getColony();
        EXPECT_TRUE(colony.isQueenAlive());
        EXPECT_EQ(colony.getCountByRole(AntRole::QUEEN), 1u);
        EXPECT_EQ(colony.getCenter(), Position(0, 0));
        EXPECT_EQ(colony.getTotalPopulation(), 1u);
        EXPECT_DOUBLE_EQ(colony.getFoodStock(), 2.0);
        EXPECT_EQ(sim.getGrid().getCell(Position(0, 0)).getType(), CellType::COLONY);
        EXPECT_NE(readAllFile(logPath).find("\n0 0 1 2 0 "), std::string::npos);
        sim.stepHour();
        EXPECT_EQ(sim.getCurrentHour(), 1);
        EXPECT_TRUE(colony.isQueenAlive());
        sim.run();
        EXPECT_EQ(sim.getCurrentHour(), 2);
        EXPECT_FALSE(colony.isQueenAlive());
        EXPECT_EQ(colony.getTotalPopulation(), 0u);
        EXPECT_NE(readAllFile(logPath).find("\n2 1 0 "), std::string::npos);
        sim.stepHour();
        EXPECT_EQ(sim.getCurrentHour(), 2);
    }
    std::remove(logPath.c_str());
}

TEST(SimulatorTest, GeneratedTerrainKeepsBirthsExpansionAndSlaverArrivals) {
    const std::string logPath = "build/test_sim_generated_colony.txt";
    SimulationConfig cfg;
    cfg.gridWidth = 9;
    cfg.gridHeight = 9;
    cfg.obstacleCoverage = 0;
    cfg.smallFoodCoverage = 0;
    cfg.largeFoodStockCount = 1;
    cfg.hoursPerDay = 2;
    cfg.colonyExpansionThreshold = 2;
    cfg.slaverMinIntervalDays = 1;
    cfg.slaverMaxIntervalDays = 1;
    cfg.seed = 42;
    {
        Simulator sim(cfg, logPath);
        sim.stepHour();
        sim.stepHour();

        const Colony& colony = sim.getColony();
        EXPECT_EQ(colony.getTotalPopulation(), 3u);
        EXPECT_EQ(colony.getCountByRole(AntRole::SLAVER), 1u);
        EXPECT_EQ(colony.getColonyCells().size(), 2u);
        int nestCells = 0;
        int foodCells = 0;
        double food = 0;
        for (int y = 0; y < cfg.gridHeight; ++y) {
            for (int x = 0; x < cfg.gridWidth; ++x) {
                const Cell& cell = sim.getGrid().getCell(Position(x, y));
                nestCells += cell.getType() == CellType::COLONY;
                foodCells += cell.getType() == CellType::FOOD;
                food += cell.getFoodAmount();
            }
        }
        EXPECT_EQ(nestCells, 2);
        EXPECT_EQ(foodCells, cfg.largeFoodStockCells);
        EXPECT_DOUBLE_EQ(food, cfg.largeFoodStockUnits + cfg.initialColonyFood);
        EXPECT_NE(readAllFile(logPath).find("\n2 1 3 "), std::string::npos);
    }
    std::remove(logPath.c_str());
}

TEST(EvolutionLoggerTest, ConfiguredDayLengthAndInvalidDayLength) {
    std::ostringstream output;
    EvolutionLogger logger(output);
    logger.logStep(10, 1, 2.0, 3.0, 5);
    EXPECT_EQ(output.str(), "10 2 1 2 3\n");
    EXPECT_THROW(logger.logStep(1, 1, 2.0, 3.0, 0), std::invalid_argument);
}

TEST(SimulatorTest, RunStopsWhenViewerCloses) {
    const std::string logPath = "build/test_sim_viewer_stop.txt";
    std::remove(logPath.c_str());

    SimulationConfig cfg;
    cfg.gridWidth = 5;
    cfg.gridHeight = 5;
    cfg.obstacleCoverage = 0.0;
    cfg.smallFoodCoverage = 0.0;
    cfg.largeFoodStockCount = 0;
    cfg.queenLifespanYears = 1;
    cfg.daysPerYear = 10;
    cfg.hoursPerDay = 24;

    Simulator sim(cfg, logPath);
    CustomViewer viewer;
    viewer.stopAfterRenders = 3;

    sim.run(&viewer);

    EXPECT_EQ(sim.getCurrentHour(), 3);
    EXPECT_EQ(viewer.renderCount, 3);
    EXPECT_FALSE(viewer.isOpen());

    std::remove(logPath.c_str());
}

TEST(EvolutionLoggerTest, DetailedRecordWritesEveryColumnInHeaderOrder) {
    std::ostringstream output;
    EvolutionLogger logger(output);
    logger.writeHeader();

    EvolutionRecord record;
    record.hour = 48;
    record.population = 10;
    record.foodStock = 1.5;
    record.totalPheromones = 20.0;
    record.minorWorkers = 4;
    record.majorWorkers = 3;
    record.scouts = 1;
    record.soldiers = 1;
    record.slavers = 2;
    record.births = 9;
    record.larvaeStolen = 2;
    record.larvaeRescued = 2;
    record.slaversKilled = 1;
    record.slaversEscaped = 0;
    record.foodCollected = 6.0;
    record.starvedAnts = 0;
    record.exploredCells = 30;
    record.nestCells = 1;
    record.carryingWorkers = 2;
    logger.logStep(record);

    std::istringstream lines(output.str());
    std::string header;
    std::string row;
    std::getline(lines, header);
    std::getline(lines, row);
    EXPECT_EQ(row, "48 2 10 1.5 20 4 3 1 1 2 9 2 2 1 0 6 0 30 1 2");

    std::istringstream headerWords(header.substr(2));
    std::istringstream rowWords(row);
    std::string word;
    int headerColumns = 0;
    int rowColumns = 0;
    while (headerWords >> word) {
        ++headerColumns;
    }
    while (rowWords >> word) {
        ++rowColumns;
    }
    EXPECT_EQ(headerColumns, rowColumns);
}

TEST(SimulatorTest, FullSizeColonyLivesOnItsInitialStock) {
    const std::string logPath = "build/test_sim_survival.txt";
    SimulationConfig cfg;
    cfg.seed = 2025;
    {
        Simulator sim(cfg, logPath);
        for (int hour = 0; hour < 40 * cfg.hoursPerDay; ++hour) {
            sim.stepHour();
        }
        const Colony& colony = sim.getColony();
        EXPECT_TRUE(colony.isQueenAlive());
        EXPECT_GT(colony.getCountByRole(AntRole::SCOUT), 0u);
        const ColonyStats& stats = colony.getStats();
        EXPECT_LE(stats.births, 40 * cfg.birthsPerDay + stats.larvaeRescued);
        EXPECT_GE(stats.births, 40 * cfg.birthsPerDay - stats.larvaeStolen);
        EXPECT_GT(stats.foodCollected + colony.getFoodStock(), 0.0);
    }
    std::remove(logPath.c_str());
}


TEST(SimulatorTest, ViewerControlsPauseAndSpeed) {
    const std::string logPath = "build/test_sim_viewer_speed.txt";
    SimulationConfig cfg;
    cfg.gridWidth = 5;
    cfg.gridHeight = 5;
    cfg.obstacleCoverage = 0.0;
    cfg.smallFoodCoverage = 0.0;
    cfg.largeFoodStockCount = 0;
    cfg.seed = 3;
    {
        Simulator sim(cfg, logPath);
        CustomViewer viewer;
        viewer.pausedRenders = 4;
        viewer.stepsPerFrame = 10;
        viewer.stopAfterRenders = 6;

        sim.run(&viewer);

        EXPECT_EQ(viewer.renderCount, 6);
        EXPECT_EQ(sim.getCurrentHour(), 20);
        EXPECT_FALSE(sim.isFinished());
    }
    std::remove(logPath.c_str());
}

TEST(SimulatorTest, FastViewerNeverStepsPastTheEnd) {
    const std::string logPath = "build/test_sim_viewer_end.txt";
    SimulationConfig cfg;
    cfg.gridWidth = 5;
    cfg.gridHeight = 5;
    cfg.obstacleCoverage = 0.0;
    cfg.smallFoodCoverage = 0.0;
    cfg.largeFoodStockCount = 0;
    cfg.queenLifespanYears = 1;
    cfg.daysPerYear = 2;
    {
        Simulator sim(cfg, logPath);
        CustomViewer viewer;
        viewer.stepsPerFrame = 100;

        sim.run(&viewer);

        EXPECT_TRUE(sim.isFinished());
        EXPECT_EQ(sim.getCurrentHour(), 2 * cfg.hoursPerDay);
        EXPECT_EQ(viewer.renderCount, 1);
    }
    std::remove(logPath.c_str());
}


TEST(ConsoleViewerTest, ReportsColonyStateAndDrawsMapAroundTheNest) {
    SimulationConfig config;
    Grid grid(7, 7);
    grid.setCell(Position(4, 3), Cell(CellType::OBSTACLE));
    Cell food(CellType::FOOD);
    food.addFoodAmount(5.0);
    grid.setCell(Position(2, 3), food);
    Colony colony(Position(3, 3), 2.0);
    colony.initialize(grid, config);
    colony.spawnAnt(AntRole::SOLDIER, Position(3, 2), 100, config);
    colony.spawnSlaver(Position(3, 4), 100);

    std::ostringstream output;
    ConsoleViewer viewer(24, 1, output);
    viewer.render(grid, colony, 24);
    viewer.render(grid, colony, 24);
    viewer.render(grid, colony, 30);

    const std::string text = output.str();
    EXPECT_NE(text.find("Grille 7x7"), std::string::npos);
    EXPECT_NE(text.find("[Jour 1 | Heure 24] Reine vivante | Population 2"), std::string::npos);
    EXPECT_NE(text.find("soldats 1"), std::string::npos);
    EXPECT_NE(text.find("Nourriture 2.000"), std::string::npos);
    EXPECT_NE(text.find("Esclavagistes 1"), std::string::npos);
    EXPECT_NE(text.find("-----\n| s |\n|*Q#|\n| X |\n-----\n"), std::string::npos);
    EXPECT_EQ(text.find("[Jour 1", text.find("[Jour 1") + 1), std::string::npos);
}
