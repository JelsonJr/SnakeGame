#include "Game.hpp"
#include <cstdlib>

int main() {
    Game* game = new Game();
    game->run();

    delete game;
    game = nullptr;

    return EXIT_SUCCESS;
}
