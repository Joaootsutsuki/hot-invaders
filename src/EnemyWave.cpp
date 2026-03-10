#include "EnemyWave.h"
#include "Renderer.h"
#include <cstdlib>

EnemyWave::EnemyWave()
    : alive(0), dir(1), eShot(0), eMove(0) {}

void EnemyWave::spawn(int wave) {
    for (int i = 0; i < MAXE; i++) enemies[i].on = false;

    int rows = 3 + wave / 3; if (rows > 6) rows = 6;
    int cols = 5 + wave / 2; if (cols > 8) cols = 8;

    int idx    = 0;
    int startX = (W - cols * 4) / 2;
    int startY = 2;

    for (int r = 0; r < rows && idx < MAXE; r++) {
        for (int c = 0; c < cols && idx < MAXE; c++) {
            int type, hp, pts;
            if      (r == 0) { type = BOMBER;  hp = 3; pts = 30; }
            else if (r <  3) { type = FIGHTER; hp = 2; pts = 20; }
            else             { type = SCOUT;   hp = 1; pts = 10; }
            enemies[idx++].spawn(startX + c * 5, startY + r * 2, type, hp, pts);
        }
    }

    alive = idx;
    eShot = 1000;
    eMove = 0;
}

void EnemyWave::draw(Renderer& r) const {
    for (int i = 0; i < MAXE; i++) enemies[i].draw(r);
}

int EnemyWave::moveInterval(int wave) const {
    if (alive <= 0) return 1000;
    int base = 800 - wave * 50; if (base < 200) base = 200;
    int iv   = base * alive / MAXE;
    if (iv < 30) iv = 30;
    return iv;
}

bool EnemyWave::update(int dt, int wave, int shipY,
                        int& fireX, int& fireY, bool& doFire) {
    doFire = false;

    /* ---- Tiro inimigo ---- */
    eShot -= dt;
    if (eShot <= 0) {
        int base = 2500 - wave * 150; if (base < 600) base = 600;
        eShot = base + rand() % 800;

        int pool[MAXE], n = 0;
        for (int i = 0; i < MAXE; i++)
            if (enemies[i].on) pool[n++] = i;

        if (n > 0) {
            int idx = pool[rand() % n];
            fireX  = enemies[idx].x;
            fireY  = enemies[idx].y + 1;
            doFire = true;
        }
    }

    /* ---- Movimento em bloco ---- */
    eMove += dt;
    if (eMove < moveInterval(wave)) return false;
    eMove = 0;

    bool wall = false;
    for (int i = 0; i < MAXE; i++) {
        if (!enemies[i].on) continue;
        int nx = enemies[i].x + dir;
        if (nx <= 0 || nx + 1 >= W - 1) { wall = true; break; }
    }

    if (wall) {
        dir = -dir;
        for (int i = 0; i < MAXE; i++) {
            if (!enemies[i].on) continue;
            enemies[i].y++;
            if (enemies[i].y >= shipY) return true; // alcançou a nave
        }
    } else {
        for (int i = 0; i < MAXE; i++)
            if (enemies[i].on) enemies[i].x += dir;
    }

    return false;
}
