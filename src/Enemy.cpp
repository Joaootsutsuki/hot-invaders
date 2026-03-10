#include "Enemy.h"
#include "Renderer.h"

const char Enemy::GLYPHS[3] = {'v', 'W', 'M'};

Enemy::Enemy()
    : x(0), y(0), type(0), hp(0), maxHp(0), pts(0), on(false) {}

void Enemy::spawn(int px, int py, int ptype, int php, int ppts) {
    x = px;  y = py;
    type = ptype;
    hp = maxHp = php;
    pts = ppts;
    on  = true;
}

bool Enemy::receiveHit(int bx, int by, int dmg) {
    if (!on) return false;
    if ((bx == x || bx == x + 1) && by == y) {
        hp -= dmg;
        if (hp <= 0) on = false;
        return true;
    }
    return false;
}

void Enemy::draw(Renderer& r) const {
    if (!on) return;
    int col = type + 2;   // 2=scout, 3=fighter, 4=bomber
    r.set(x,     y, GLYPHS[type], col);
    r.set(x + 1, y, GLYPHS[type], col);
}
