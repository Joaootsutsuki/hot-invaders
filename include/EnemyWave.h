#pragma once
#include "constants.h"
#include "Enemy.h"

class Renderer;

/* ================================================================
   EnemyWave
   Responsabilidade: gerenciar a formação de inimigos de uma wave —
   spawn, movimento em bloco, direção e timing de disparo.
   ================================================================ */
class EnemyWave {
public:
    Enemy enemies[MAXE];
    int   alive;   // inimigos ainda vivos
    int   dir;     // +1 direita / -1 esquerda
    int   eShot;   // timer próximo tiro inimigo (ms)
    int   eMove;   // acumulador de tempo pro movimento (ms)

    EnemyWave();

    /* Monta a formação com base no número da wave */
    void spawn(int wave);

    /* Desenha todos os inimigos vivos */
    void draw(Renderer& r) const;

    /*
     * Atualiza lógica da wave (tiro + movimento em bloco).
     * Parâmetros de saída:
     *   fireX, fireY — posição da bala a disparar
     *   doFire       — true se um tiro deve ser emitido
     * Retorna true se algum inimigo alcançou a linha do jogador
     * (condição de game over).
     */
    bool update(int dt, int wave, int shipY,
                int& fireX, int& fireY, bool& doFire);

private:
    /* Intervalo de movimento decresce com menos inimigos / wave maior */
    int moveInterval(int wave) const;
};
