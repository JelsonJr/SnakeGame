#pragma once

#include "Snake.hpp"
#include "Position.hpp"

class Fruit
{
public:
    void spawn(const Area& area, const Snake& snake);
    Position getPosition() const;

private:
    Position pos;
};
