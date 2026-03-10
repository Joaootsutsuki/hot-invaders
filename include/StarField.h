#pragma once
#include "constants.h"

class Renderer;

/* ================================================================
   StarField
   Responsabilidade: gerar posições aleatórias e desenhar o fundo
   estrelado no framebuffer.
   ================================================================ */
class StarField {
    int starX[NSTARS];
    int starY[NSTARS];

public:
    /* Preenche arrays com coordenadas aleatórias */
    void generate();

    /* Escreve '.' nas posições das estrelas */
    void draw(Renderer& r) const;
};
