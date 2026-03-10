#pragma once

/* ----------------------------------------------------------------
   DIMENSÕES E LIMITES
   ---------------------------------------------------------------- */
const int W      = 58;
const int H      = 22;
const int MAXB   = 48;
const int MAXE   = 54;
const int NSTARS = 30;

/* ----------------------------------------------------------------
   TIPOS DE INIMIGO
   ---------------------------------------------------------------- */
const int SCOUT   = 0;
const int FIGHTER = 1;
const int BOMBER  = 2;

/* ----------------------------------------------------------------
   SEQUÊNCIAS ANSI DE COR
   ---------------------------------------------------------------- */
#define RST "\033[0m"
#define DIM "\033[2m"
#define R_  "\033[1;31m"
#define G_  "\033[1;32m"
#define Y_  "\033[1;33m"
#define B_  "\033[1;34m"
#define M_  "\033[1;35m"
#define C_  "\033[1;36m"
#define WH  "\033[1;37m"
