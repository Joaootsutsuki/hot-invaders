#pragma once
#include "constants.h"

class Renderer;

/* ================================================================
   Ship  (nave do jogador)
   Responsabilidade: estado e comportamento da nave controlada
   pelo usuário.
   ================================================================ */
class Ship {
public:
    int  x, y;
    int  hp, hpMax;
    long score;
    int  wave;

    Ship();

    /* Reinicia posição e HP preservando score e wave */
    void resetForWave();

    void moveLeft();
    void moveRight();

    /* Retorna true se a bala (bx, by) acerta a hitbox da nave */
    bool isHitBy(int bx, int by) const;

    /* Desenha no framebuffer */
    void draw(Renderer& r) const;
};
