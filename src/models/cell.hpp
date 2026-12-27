#ifndef MODELS_CELL_HPP
#define MODELS_CELL_HPP

enum class CellType
{
    EMPTY,
    FOOD,
    COLONY,
    OBSTACLE
};

class Cell
{
private:
    CellType type;
    double foodAmount;
    double pheromoneLevel;
    bool explored;

public:
    Cell();
    explicit Cell(CellType type);

    void evaporate(double rate = 0.05);

    CellType getType() const;
    void setType(CellType newType);
    double getFoodAmount() const;
    void addFoodAmount(double food);
    void removeFoodAmount(double food);
    double takeFood(double food);
    void dropFood(double food);
    double getPheromoneLevel() const;
    void setPheromoneLevel(double pheromone, double saturation = 1000.0);
    bool isExplored() const;
    void setExplore();
    void setExplored(bool value);
    bool isObstacle() const;
};

#endif