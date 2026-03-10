#include "Bullet.h"
#include "Renderer.h"

Bullet::Bullet()
    : x(0), y(0), dy(0), dmg(0), on(false), foe(false) {}

void Bullet::spawn(int px, int py, int pdy, int pdmg, bool pfoe) {
    x   = px;  y   = py;
    dy  = pdy; dmg = pdmg;
    on  = true; foe = pfoe;
}

void Bullet::move() {
    y += dy;
}

bool Bullet::outOfBounds() const {
    return y < 0 || y >= H;
}

void Bullet::draw(Renderer& r) const {
    if (on)
        r.set(x, y, foe ? '*' : '|', foe ? 6 : 5);
}
