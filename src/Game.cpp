#include "Game.h"
#include "Terminal.h"
#include "constants.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <conio.h>
#include <windows.h>

Game::Game() : running(true), dead(false), pcd(0) {}

// Tela de título
void Game::showTitle() {
    Terminal::cls();
    Terminal::showCursor();
    printf(WH "  Inimigos:\n" RST);
    printf("    " G_ "[v]" WH " Scout   " DIM "1HP " RST
           "  " Y_ "[W]" WH " Fighter  " DIM "2HP\n" RST);
    printf("    " R_ "[M]" WH " Bomber  " DIM "3HP\n\n" RST);
    printf(WH "  Controles:\n" RST);
    printf("    " G_ "[A][D]" WH " ou setas - mover\n" RST);
    printf("    " G_ "[ESPACO]" WH "        - atirar (pode segurar!)\n" RST);
    printf("    " R_ "[Q][ESC]" WH "        - sair\n\n" RST);
    printf(C_ "  Pressione ENTER ou ESPACO para comecar...\n" RST);
    fflush(stdout);
    int ch;
    do { ch = _getch(); } while (ch != '\r' && ch != '\n' && ch != ' ');
    Terminal::hideCursor();
}

// Tela de game over
void Game::showGameOver() {
    Terminal::showCursor();
    Terminal::cls();
    printf(R_ "\n\n  +--------------------------------------+\n");
    printf(R_ "  |" WH "            GAME  OVER                " R_ "|\n");
    printf(R_ "  +--------------------------------------+\n\n" RST);
    printf(WH "  Pontuacao    : " Y_ "%ld\n"  RST, ship.score);
    printf(WH "  Waves        : " Y_ "%d\n\n" RST, ship.wave - 1);
    if (ship.wave > 5)
        printf(G_ "  Parabens! Voce chegou longe!\n\n" RST);
    printf(C_ "  Qualquer tecla para sair..." RST "\n");
    fflush(stdout);
    _getch();
}

// Render: monta tudo no framebuffer e despacha de uma vez
void Game::render() {
    renderer.clear();
    stars.draw(renderer);
    ship.draw(renderer);
    wave.draw(renderer);
    bman.draw(renderer);
    renderer.drawFrame(ship.hp, ship.hpMax, ship.score, ship.wave);
}

// input, balas, colisões, lógica da wave
void Game::update(double dt) {
    int idt = (int)dt;

    /* Movimento da nave */
    if (Terminal::keyDown(VK_LEFT) || Terminal::keyDown('A')) ship.moveLeft();
    if (Terminal::keyDown(VK_RIGHT) || Terminal::keyDown('D')) ship.moveRight();

    /* Tiro do jogador */
    pcd -= idt;
    if (Terminal::keyDown(VK_SPACE) && pcd <= 0) {
        bman.fire(ship.x, ship.y - 1, -1, 1, false);
        pcd = 250;
    }

    /* Movimento das balas */
    bool stepped = bman.update(idt);

    if (stepped) {
        for (int i = 0; i < MAXB; i++) {
            Bullet& b = bman.bullets[i];
            if (!b.on || b.foe) continue;
            for (int e = 0; e < MAXE; e++) {
                Enemy& en = wave.enemies[e];
                if (!en.on) continue;
                if (en.receiveHit(b.x, b.y, b.dmg)) {
                    b.on = false;
                    if (!en.on) {
                        ship.score += en.pts;
                        wave.alive--;
                    }
                    break;
                }
            }
        }

        /* Colisão: balas inimigas vs jogador */
        for (int i = 0; i < MAXB; i++) {
            Bullet& b = bman.bullets[i];
            if (!b.on || !b.foe) continue;
            if (ship.isHitBy(b.x, b.y)) {
                b.on = false;
                ship.hp--;
                if (ship.hp <= 0) { dead = true; running = false; }
            }
        }
    }

    if (wave.alive <= 0) return;

    /* Lógica da wave (movimento em bloco + tiro inimigo) */
    int  fireX, fireY;
    bool doFire;
    bool reached = wave.update(idt, ship.wave, ship.y, fireX, fireY, doFire);

    if (doFire)  bman.fire(fireX, fireY, 1, 1, true);
    if (reached) { dead = true; running = false; }
}

// Loop principal
void Game::run() {
    showTitle();
    srand((unsigned)time(0));

    stars.generate();
    ship.resetForWave();
    wave.spawn(ship.wave);
    Terminal::cls();

    double prev = Terminal::nowMs();

    while (running) {
        double now = Terminal::nowMs();
        double dt  = now - prev;
        prev = now;
        if (dt > 50) dt = 50;

        if (Terminal::quitPressed()) { running = false; break; }

        update(dt);
        render();

        /* Wave completa — avança sem reiniciar o score */
        if (wave.alive <= 0 && !dead) {
            Sleep(300);
            ship.wave++;
            ship.resetForWave();
            wave.spawn(ship.wave);
            bman.reset();
            Terminal::cls();
            prev = Terminal::nowMs();
        }

        double elapsed = Terminal::nowMs() - prev + (Terminal::nowMs() - now);
        int toSleep = 16 - (int)elapsed;
        if (toSleep > 0) Sleep(toSleep);
    }

    showGameOver();
}
