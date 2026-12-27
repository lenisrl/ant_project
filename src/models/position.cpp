#include "position.hpp"

Position::Position()
    : x(0), y(0)
{
}

Position::Position(int x, int y)
    : x(x), y(y)
{
}

void Position::setX(int x)
{
    this->x = x;
}

void Position::setY(int y)
{
    this->y = y;
}
