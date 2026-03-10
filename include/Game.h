#pragma once
#include "Ship.h"
#include "EnemyWave.h"
#include "BulletManager.h"
#include "StarField.h"
#include "Renderer.h"

/* ================================================================
   Game
   Responsabilidade: orquestrar todos os sistemas, executar o loop
   principal e exibir as telas de início / fim.
   ================================================================ */
class Game {
    Ship          ship;
    EnemyWave     wave;
    BulletManager bman;
    StarField     stars;
    Renderer      renderer;

    bool running;
    bool dead;
    int  pcd;   // cooldown do tiro do jogador (ms)

    void showTitle();
    void showGameOver();
    void render();
    void update(double dt);

public:
    Game();
    void run();
};
