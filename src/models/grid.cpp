#include "grid.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace
{
constexpr double kNegligiblePheromone = 1e-6;

int validateDimension(int dimension)
{
    if (dimension <= 0 || dimension % 2 == 0)
        throw std::invalid_argument("Grid dimensions must be positive and odd");
    return dimension;
}
}

Grid::Grid(int width, int height, const SimulationConfig& config)
    : width(validateDimension(width)), height(validateDimension(height)),
      cells(this->height, std::vector<Cell>(this->width)),
      maxCellCapacity(config.maxCellCapacity),
      maxColonyCellCapacity(config.maxColonyCellCapacity),
      pheromoneSaturation(config.pheromoneSaturation),
      evaporationRate(config.evaporationRate), diffusionRate(config.diffusionRate),
      occupancy(static_cast<std::size_t>(this->width) * this->height, 0),
      traffic(occupancy.size(), 0)
{
    if (maxCellCapacity <= 0 || maxColonyCellCapacity <= 0 ||
        !std::isfinite(pheromoneSaturation) || pheromoneSaturation <= 0.0 ||
        !std::isfinite(evaporationRate) || evaporationRate < 0.0 || evaporationRate > 1.0 ||
        !std::isfinite(diffusionRate) || diffusionRate < 0.0 || diffusionRate > 1.0)
        throw std::invalid_argument("Invalid cell capacity or pheromone parameters");
}

int Grid::getWidth() const
{
    return width;
}

int Grid::getHeight() const
{
    return height;
}

void Grid::setWidth(int newWidth)
{
    validateDimension(newWidth);
    if (newWidth == width)
        return;
    for (auto& row : cells)
        row.resize(newWidth);
    width = newWidth;
    occupancy.assign(static_cast<std::size_t>(width) * height, 0);
    traffic.assign(occupancy.size(), 0);
    maxTraffic = 0;
}

void Grid::setHeight(int newHeight)
{
    validateDimension(newHeight);
    if (newHeight == height)
        return;
    cells.resize(newHeight);
    for (int y = height; y < newHeight; ++y)
        cells[y].resize(width);
    height = newHeight;
    occupancy.assign(static_cast<std::size_t>(width) * height, 0);
    traffic.assign(occupancy.size(), 0);
    maxTraffic = 0;
}

Cell& Grid::getCell(const Position& pos)
{
    if (!isValidPosition(pos))
        throw std::out_of_range("Position out of grid bounds");
    return cells[pos.getY()][pos.getX()];
}

const Cell& Grid::getCell(const Position& pos) const
{
    if (!isValidPosition(pos))
        throw std::out_of_range("Position out of grid bounds");
    return cells[pos.getY()][pos.getX()];
}

void Grid::setCell(const Position& pos, const Cell& cell)
{
    if (!isValidPosition(pos))
        throw std::out_of_range("Position out of grid bounds");
    cells[pos.getY()][pos.getX()] = cell;
}

void Grid::updatePheromones()
{
    if (diffusionRate == 0.0)
    {
        for (auto& row : cells)
            for (auto& cell : row)
            {
                if (cell.getPheromoneLevel() == 0.0)
                    continue;
                if (cell.getType() == CellType::OBSTACLE)
                    cell.setPheromoneLevel(0.0, pheromoneSaturation);
                else
                {
                    cell.evaporate(evaporationRate);
                    const double level = cell.getPheromoneLevel();
                    cell.setPheromoneLevel(level < kNegligiblePheromone ? 0.0 : level, pheromoneSaturation);
                }
            }
        return;
    }

    pheromoneBuffer.resize(static_cast<std::size_t>(width) * height);
    std::fill(pheromoneBuffer.begin(), pheromoneBuffer.end(), 0.0);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
        {
            Cell& cell = cells[y][x];
            if (cell.getType() == CellType::OBSTACLE || cell.getPheromoneLevel() == 0.0)
                continue;
            cell.evaporate(evaporationRate);
            const double remaining = cell.getPheromoneLevel();
            if (remaining == 0.0)
                continue;

            const auto neighbors = getNeighbors(Position(x, y));
            Neighbors traversable;
            for (const Position& neighbor : neighbors)
                if (cells[neighbor.getY()][neighbor.getX()].getType() != CellType::OBSTACLE)
                    traversable.positions[traversable.count++] = neighbor;

            const auto index = static_cast<std::size_t>(y) * width + x;
            if (traversable.size() == 0)
            {
                pheromoneBuffer[index] += remaining;
                continue;
            }
            const double diffused = remaining * diffusionRate;
            pheromoneBuffer[index] += remaining - diffused;
            const double share = diffused / traversable.size();
            for (const Position& neighbor : traversable)
                pheromoneBuffer[static_cast<std::size_t>(neighbor.getY()) * width + neighbor.getX()] += share;
        }

    // Les traces négligeables sont effacées : sinon la diffusion finit par toucher toute la carte.
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x)
        {
            const double level = pheromoneBuffer[static_cast<std::size_t>(y) * width + x];
            cells[y][x].setPheromoneLevel(level < kNegligiblePheromone ? 0.0 : level, pheromoneSaturation);
        }
}

bool Grid::isValidPosition(const Position& pos) const
{
    return pos.getX() >= 0 && pos.getX() < width &&
           pos.getY() >= 0 && pos.getY() < height;
}

Grid::Neighbors Grid::getNeighbors(const Position& pos) const
{
    Neighbors result;
    if (!isValidPosition(pos))
        return result;
    const int x = pos.getX();
    const int y = pos.getY();
    if (x > 0)
        result.positions[result.count++] = Position(x - 1, y);
    if (x + 1 < width)
        result.positions[result.count++] = Position(x + 1, y);
    if (y > 0)
        result.positions[result.count++] = Position(x, y - 1);
    if (y + 1 < height)
        result.positions[result.count++] = Position(x, y + 1);
    return result;
}

int Grid::getCellCapacity(const Position& pos) const
{
    switch (getCell(pos).getType())
    {
    case CellType::OBSTACLE:
        return 0;
    case CellType::COLONY:
        return maxColonyCellCapacity;
    default:
        return maxCellCapacity;
    }
}

bool Grid::canOccupy(const Position& pos, int count) const
{
    const int capacity = getCellCapacity(pos);
    return count >= 0 && count <= capacity;
}

std::size_t Grid::indexOf(const Position& pos) const
{
    if (!isValidPosition(pos))
        throw std::out_of_range("Position out of grid bounds");
    return static_cast<std::size_t>(pos.getY()) * width + pos.getX();
}

int Grid::getOccupancy(const Position& pos) const
{
    return occupancy[indexOf(pos)];
}

bool Grid::hasRoom(const Position& pos) const
{
    return isValidPosition(pos) && canOccupy(pos, getOccupancy(pos) + 1);
}

void Grid::addOccupant(const Position& pos)
{
    ++occupancy[indexOf(pos)];
}

void Grid::removeOccupant(const Position& pos)
{
    int& count = occupancy[indexOf(pos)];
    if (count > 0)
        --count;
}

void Grid::clearOccupancy()
{
    std::fill(occupancy.begin(), occupancy.end(), 0);
}

int Grid::getTraffic(const Position& pos) const
{
    return traffic[indexOf(pos)];
}

int Grid::getMaxTraffic() const
{
    return maxTraffic;
}

void Grid::recordPassage(const Position& pos)
{
    maxTraffic = std::max(maxTraffic, ++traffic[indexOf(pos)]);
}
