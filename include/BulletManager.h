#pragma once
#include "constants.h"
#include "Bullet.h"

class Renderer;

/* ================================================================
   BulletManager
   ================================================================ */
class BulletManager {
public:
    Bullet bullets[MAXB];
    int    bMove;   // acumulador de tempo (ms)

    BulletManager();

    /* Desativa todas as balas e zera o acumulador */
    void reset();

    /* Ocupa o primeiro slot livre e dispara uma bala */
    void fire(int x, int y, int dy, int dmg, bool foe);

    /*
     * Avança o acumulador em dt ms.
     * Quando bMove >= 50 move todas as balas ativas um passo e
     * desativa as que saíram do campo.
     * Retorna true se houve um passo de movimento neste frame
     * (sinal para o Game verificar colisões).
     */
    bool update(int dt);

    /* Desenha todas as balas ativas no framebuffer */
    void draw(Renderer& r) const;
};
