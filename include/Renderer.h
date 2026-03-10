#pragma once
#include "constants.h"

/* ================================================================
   Cell
   Struct de dado: uma célula do framebuffer (char + índice de cor).
   ================================================================ */
struct Cell {
    char ch;
    int  color; // índice em Renderer::PAL[]
};

/* ================================================================
   Renderer
   Responsabilidade: framebuffer 2D + buffer de saída único;
   renderiza tudo de uma vez para evitar flickering.
   ================================================================ */
class Renderer {
    Cell fb[H][W];
    char obuf[65536];
    int  olen;

    static const char* PAL[];   // mapa índice → sequência de cor ANSI

    void oa(const char* s);     // acrescenta string ao obuf
    void oc(char c);            // acrescenta char ao obuf
    void renderCell(int x, int y);

public:
    Renderer();

    /* Preenche o framebuffer com espaços sem cor */
    void clear();

    /* Escreve um char no framebuffer; ignora fora dos limites */
    void set(int x, int y, char ch, int color);

    /* Monta borda + linhas + HUD e despacha tudo em um único fwrite */
    void drawFrame(int hp, int hpMax, long score, int wave);
};
