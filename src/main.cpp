#include "ui/renderer.hpp"

#include <exception>
#include <iostream>

int main()
{
    try {
        SimulationConfig config;
        config.gridWidth = 211;
        config.gridHeight = 201;
        config.queenLifespanYears = 10;
        config.initialColonyFood = 2;

        Simulator simulator(config);
        const Grid& grid = simulator.getGrid();

#ifdef USE_SFML
        SfmlViewer viewer(grid.getWidth(), grid.getHeight());
        viewer.render(grid, simulator.getColony(), simulator.getCurrentHour());
        simulator.run(&viewer);
        while (viewer.isOpen()) {
            viewer.render(grid, simulator.getColony(), simulator.getCurrentHour());
        }
#else
        ConsoleViewer viewer(24 * 7, 15);
        viewer.render(grid, simulator.getColony(), simulator.getCurrentHour());
        simulator.run(&viewer);
#endif
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Initialisation impossible : " << error.what() << std::endl;
        return 1;
    }
}