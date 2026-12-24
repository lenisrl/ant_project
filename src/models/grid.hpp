#ifndef MODELS_GRID_HPP
#define MODELS_GRID_HPP

#include <array>
#include <cstddef>
#include <vector>
#include "../config.hpp"
#include "cell.hpp"
#include "position.hpp"

class Grid
{
private:
    int width;
    int height;
    std::vector<std::vector<Cell>> cells;
    int maxCellCapacity;
    int maxColonyCellCapacity;
    double pheromoneSaturation;
    double evaporationRate;
    double diffusionRate;
    std::vector<double> pheromoneBuffer;
    std::vector<int> occupancy;
    std::vector<int> traffic;
    int maxTraffic = 0;

    std::size_t indexOf(const Position& pos) const;

public:
    class Neighbors
    {
        friend class Grid;
        std::array<Position, 4> positions;
        std::size_t count = 0;

    public:
        const Position* begin() const { return positions.data(); }
        const Position* end() const { return positions.data() + count; }
        std::size_t size() const { return count; }
    };

    Grid(int width, int height, const SimulationConfig& config = {});

    int getWidth() const;
    int getHeight() const;
    void setWidth(int width);
    void setHeight(int height);

    Cell& getCell(const Position& pos);
    const Cell& getCell(const Position& pos) const;
    void setCell(const Position& pos, const Cell& cell);

    void updatePheromones();
    bool isValidPosition(const Position& pos) const;
    Neighbors getNeighbors(const Position& pos) const;
    int getCellCapacity(const Position& pos) const;
    bool canOccupy(const Position& pos, int count) const;

    int getOccupancy(const Position& pos) const;
    bool hasRoom(const Position& pos) const;
    void addOccupant(const Position& pos);
    void removeOccupant(const Position& pos);
    void clearOccupancy();

    int getTraffic(const Position& pos) const;
    int getMaxTraffic() const;
    void recordPassage(const Position& pos);
};

#endif
