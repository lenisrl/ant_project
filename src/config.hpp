#ifndef ANT_PROJECT_CONFIG_HPP
#define ANT_PROJECT_CONFIG_HPP

#include <array>
#include <cstdint>
#include <optional>

struct SimulationConfig {
    int gridWidth = 211;
    int gridHeight = 201;
    std::optional<std::uint32_t> seed;
    double obstacleCoverage = 0.30;
    // Fractions du nombre de blocs, pour des tailles de 1 à 6 cases.
    std::array<double, 6> obstacleBlockFractions{0.50, 0.30, 0.10, 0.05, 0.04, 0.01};
    double smallFoodCoverage = 0.0002;
    double smallFoodUnits = 10.0;
    int largeFoodStockCount = 2;
    int largeFoodStockCells = 5;
    double largeFoodStockUnits = 100000.0;
    int foodBorderDistance = 2;
    int initialColonyFood = 2;
    int maxCellCapacity = 12;
    int maxColonyCellCapacity = 100;
    int colonyExpansionThreshold = 100;
    double pheromoneSaturation = 1000.0;
    double evaporationRate = 0.05;
    double diffusionRate = 0.002;
    double majorWorkerPheromoneReserve = 500.0;
    // Part de la réserve déposée à chaque case du retour : dose décroissante mais jamais nulle.
    double pheromoneDepositRatio = 0.1;
    // Probabilité qu'une ouvrière ignore les phéromones pour explorer une autre case.
    double workerExplorationRate = 0.1;
    double foodUnitsPerTrip = 1.0;
    int slaverMinIntervalDays = 5;
    int slaverMaxIntervalDays = 10;
    int queenLifespanYears = 10;
    int antLifespanYears = 1;
    int hoursPerDay = 24;
    int daysPerYear = 365;
    double queenDailyFood = 0.01;
    double antDailyFood = 0.001;
    double slaverDailyFood = 0.001;
    int colonyMaxHungerDays = 10;
    int slaverMaxHungerDays = 10;
    int birthsPerDay = 2;
    double workerBirthProbability = 0.80;
    double soldierBirthProbability = 0.15;
    int workerMinorDays = 15;
    int scoutMinorDays = 2;
    int soldierPatrolDays = 100;
    int larvaeStolenPerAttack = 2;
    double soldierKillProbability = 0.5;
};

#endif
