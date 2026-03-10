#include "BulletManager.h"
#include "Renderer.h"

BulletManager::BulletManager() : bMove(0) {}

void BulletManager::reset() {
    bMove = 0;
    for (int i = 0; i < MAXB; i++) bullets[i].on = false;
}

void BulletManager::fire(int x, int y, int dy, int dmg, bool foe) {
    for (int i = 0; i < MAXB; i++) {
        if (!bullets[i].on) {
            bullets[i].spawn(x, y, dy, dmg, foe);
            return;
        }
    }
}

bool BulletManager::update(int dt) {
    bMove += dt;
    if (bMove < 50) return false;
    bMove -= 50;

    for (int i = 0; i < MAXB; i++) {
        if (!bullets[i].on) continue;
        bullets[i].move();
        if (bullets[i].outOfBounds()) bullets[i].on = false;
    }
    return true;
}

void BulletManager::draw(Renderer& r) const {
    for (int i = 0; i < MAXB; i++) bullets[i].draw(r);
}
