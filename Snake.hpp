#pragma once

#include "Position.hpp"
#include "Direction.hpp"
#include <array>
#include <deque>

constexpr unsigned short int MAX_SIZE = 260;

class Snake
{
public:
    Snake();
    void reset();
    void update();
    void grow();
    bool checkSelfColision() const;
    Position getHead() const;
    const std::array<Position, MAX_SIZE>& getBody() const;
    unsigned short int getSize() const;
    void setDirection(Direction newDir);

private:
    static constexpr std::size_t INPUT_BUFFER_LIMIT = 2;
    unsigned short int size;
    std::array<Position, MAX_SIZE> pos;
    std::deque<Direction> directionBuffer;
    Direction dir;
    bool isValidDirection(Direction newDir, Direction baseDir) const;
};