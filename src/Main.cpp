#include "Terminal.h"
#include "Game.h"

int main() {
    Terminal::enableAnsi();
    Game game;
    game.run();
    return 0;
}
