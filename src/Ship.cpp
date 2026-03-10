#include "Ship.h"
#include "Renderer.h"

Ship::Ship()
    : x(W / 2), y(H - 2), hp(5), hpMax(5), score(0), wave(1) {}

void Ship::resetForWave() {
    x     = W / 2;
    y     = H - 2;
    hpMax = 5;
    hp    = hpMax;
}

void Ship::moveLeft()  { if (x > 1)      x--; }
void Ship::moveRight() { if (x < W - 2)  x++; }

bool Ship::isHitBy(int bx, int by) const {
    return bx >= x - 1 && bx <= x + 1 && by == y;
}

void Ship::draw(Renderer& r) const {
    r.set(x - 1, y, '/',  7);
    r.set(x,     y, '^',  7);
    r.set(x + 1, y, '\\', 7);
}
