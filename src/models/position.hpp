#ifndef MODELS_POSITION_HPP
#define MODELS_POSITION_HPP

class Position
{
private:
    int x;
    int y;

public:
    Position();
    Position(int x, int y);

    // Appelées à chaque déplacement de fourmi : définies inline pour éviter un appel de fonction.
    inline int getX() const { return x; }
    inline int getY() const { return y; }
    void setX(int x);
    void setY(int y);

    inline bool operator==(const Position& other) const
    {
        return x == other.x && y == other.y;
    }
    inline bool operator<(const Position& other) const
    {
        return y < other.y || (y == other.y && x < other.x);
    }
};

#endif
