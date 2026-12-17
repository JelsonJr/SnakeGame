#include "Fruit.hpp"
#include <random>

void Fruit::spawn(const Area& area, const Snake& snake)
{
    static std::mt19937 rng{ std::random_device{}() };
    std::uniform_int_distribution<int> distX(area.left, area.left + area.width - 1);
    std::uniform_int_distribution<int> distY(area.top, area.top + area.height - 1);

    while (true)
    {
        Position candidate{ distX(rng), distY(rng) };

        bool collision = false;
        for (int i = 0; i < snake.getSize(); i++)
        {
            if (snake.getBody()[i].x == candidate.x &&
                snake.getBody()[i].y == candidate.y)
            {
                collision = true;
                break;
            }
        }

        if (!collision)
        {
            pos = candidate;
            return;
        }
    }
}

Position Fruit::getPosition() const
{
    return pos;
}
