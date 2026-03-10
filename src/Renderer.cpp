#include "Renderer.h"
#include <cstring>
#include <cstdio>

const char* Renderer::PAL[] = {
    "",   /* 0  vazio        */
    DIM,  /* 1  estrela      */
    G_,   /* 2  scout        */
    Y_,   /* 3  fighter      */
    R_,   /* 4  bomber       */
    C_,   /* 5  bala jogador */
    R_,   /* 6  bala inimigo */
    B_,   /* 7  nave jogador */
};

Renderer::Renderer() : olen(0) {}

void Renderer::oa(const char* s) {
    int l = (int)strlen(s);
    memcpy(obuf + olen, s, l);
    olen += l;
}

void Renderer::oc(char c) {
    obuf[olen++] = c;
}

void Renderer::renderCell(int x, int y) {
    Cell* c = &fb[y][x];
    if (c->color == 0) { oc(' '); return; }
    oa(PAL[c->color]);
    oc(c->ch);
    oa(RST);
}

void Renderer::clear() {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            fb[y][x].ch    = ' ';
            fb[y][x].color = 0;
        }
}

void Renderer::set(int x, int y, char ch, int color) {
    if (x >= 0 && x < W && y >= 0 && y < H) {
        fb[y][x].ch    = ch;
        fb[y][x].color = color;
    }
}

void Renderer::drawFrame(int hp, int hpMax, long score, int wave) {
    oa("\033[H");
    oa(C_ "+");
    for (int i = 0; i < W; i++) oa("-");
    oa("+\n" RST);

    for (int y = 0; y < H; y++) {
        oa(C_ "|" RST);
        for (int x = 0; x < W; x++) renderCell(x, y);
        oa(C_ "|\n" RST);
    }

    oa(C_ "+");
    for (int i = 0; i < W; i++) oa("-");
    oa("+\n" RST);

    char tmp[256];
    sprintf(tmp,
        WH "  HP:" RST " %d/%d  "
        Y_ "Score:" RST " %ld  "
        C_ "Wave:" RST " %d  "
        DIM "[Q/ESC] sair\n" RST,
        hp, hpMax, score, wave);
    oa(tmp);

    obuf[olen] = '\0';
    fwrite(obuf, 1, olen, stdout);
    fflush(stdout);
    olen = 0;
}
