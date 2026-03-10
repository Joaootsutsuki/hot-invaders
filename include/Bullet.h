#pragma once
#include "constants.h"

class Renderer;

/* ================================================================
   Bullet
   Responsabilidade: representar uma bala (do jogador ou inimigo),
   mover-se e detectar saída do campo.
   ================================================================ */
class Bullet {
public:
    int  x, y;   // posição atual
    int  dy;     // direção: -1 sobe (jogador), +1 desce (inimigo)
    int  dmg;    // dano ao acertar
    bool on;     // está ativa?
    bool foe;    // true = bala inimiga

    Bullet();

    /* Ativa a bala com os parâmetros fornecidos */
    void spawn(int px, int py, int pdy, int pdmg, bool pfoe);

    /* Avança a posição em dy */
    void move();

    /* Retorna true se saiu dos limites do campo */
    bool outOfBounds() const;

    /* Desenha no framebuffer */
    void draw(Renderer& r) const;
};
