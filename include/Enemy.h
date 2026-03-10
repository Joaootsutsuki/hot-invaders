#pragma once
#include "constants.h"

class Renderer;

/* ================================================================
   Enemy
   Responsabilidade: representar um inimigo (Scout / Fighter /
   Bomber), receber dano e desenhar no framebuffer.
   ================================================================ */
class Enemy {
public:
    int  x, y;     // posição
    int  type;     // SCOUT | FIGHTER | BOMBER
    int  hp;
    int  maxHp;
    int  pts;      // pontos concedidos ao morrer
    bool on;       // está vivo?

    /* Glyphs indexados pelo tipo do inimigo */
    static const char GLYPHS[3];

    Enemy();

    /* Inicializa o inimigo com os parâmetros fornecidos */
    void spawn(int px, int py, int ptype, int php, int ppts);

    /*
     * Verifica se a bala (bx, by) acerta este inimigo e aplica dano.
     * Retorna true se houve colisão; após a chamada, on==false indica
     * que o inimigo foi destruído.
     */
    bool receiveHit(int bx, int by, int dmg);

    /* Desenha no framebuffer */
    void draw(Renderer& r) const;
};
