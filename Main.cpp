/* ================================================================
   COSMO DEFENDER v2.0  —  Windows Edition
   Space Invaders ASCII — C++ sem classes, sem libs graficas

   MELHORIAS v2.0:
     · Framebuffer duplo: toda a tela e montada numa string gigante
       e enviada ao console em UM UNICO fwrite() — zero flickering
     · Input via GetAsyncKeyState(): detecta tecla SEGURADA em
       tempo real, sem delay e sem buffer acumulado
     · Loop com QueryPerformanceCounter para delta-time real (ms)
       — velocidade consistente em qualquer PC
     · Inimigos aceleram conforme ficam menos (Space Invaders classico)
     · Tiro automatico ao segurar ESPACO (com cooldown)

   Compilar:  g++ -o cosmo_defender.exe cosmo_defender.cpp
   Executar:  cosmo_defender.exe
   ================================================================ */

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cmath>
#include <conio.h>
#include <windows.h>

/* ----------------------------------------------------------------
   HABILITA ANSI NO CONSOLE DO WINDOWS 10+
   ---------------------------------------------------------------- */
void enableAnsi() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD  m = 0;
    GetConsoleMode(h, &m);
    SetConsoleMode(h, m | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    /* Aumenta o buffer do console para evitar scroll indesejado */
    COORD sz = { 100, 50 };
    SetConsoleScreenBufferSize(h, sz);
    SMALL_RECT wr = { 0, 0, 79, 34 };
    SetConsoleWindowInfo(h, 1, &wr);
}

/* ----------------------------------------------------------------
   CONSTANTES
   ---------------------------------------------------------------- */
const int W          = 58;
const int H          = 22;
const int MAXB       = 48;
const int MAXE       = 54;
const int MAXP       = 8;
const int NSTARS     = 30;
const int BASE_PRICE = 20;

const int SCOUT = 0, FIGHT = 1, BOMB = 2, BOSS = 3;
const int PU_HP = 0, PU_SP = 1, PU_GOLD = 2, PU_HASTE = 3;

/* Codigos ANSI */
#define RST "\033[0m"
#define DIM "\033[2m"
#define R_  "\033[1;31m"
#define G_  "\033[1;32m"
#define Y_  "\033[1;33m"
#define B_  "\033[1;34m"
#define M_  "\033[1;35m"
#define C_  "\033[1;36m"
#define WH  "\033[1;37m"

/* ================================================================
   STRUCTS
   ================================================================ */
struct Ship {
    int  x, y, hp, hpMax, sp, spMax, spd, rof, dmg, ifr;
    long score;
    int  wave, gold;
    int  lHp, lSp, lSpd, lRof, lDmg;
};

struct Bullet { int x, y, dy, dmg; bool on, foe; };
struct Enemy  { int x, y, type, hp, maxHp, pts; bool on; };
struct Pup    { int x, y, type, ttl; bool on; };

/* ================================================================
   GLOBALS
   ================================================================ */
/* --- framebuffer de CELULAS: armazena glifo + indice de cor --- */
struct Cell { char ch; int color; };   /* color 0-9, veja tabela abaixo */
Cell   fb[H][W];

/* Paleta: indice → codigo ANSI (string curta) */
const char *PAL[] = {
    " ",           /* 0  espaco vazio       */
    DIM ".",       /* 1  estrela            */
    G_  "v",       /* 2  scout              */
    Y_  "W",       /* 3  fighter            */
    R_  "M",       /* 4  bomber             */
    M_  "@",       /* 5  boss corpo         */
    M_  "[@]",     /* ignorado — boss usa 3 */
    C_  "|",       /* 7  bala jogador       */
    R_  "*",       /* 8  bala inimigo       */
    B_  "/",       /* 9  nave esq           */
    B_  "^",       /* 10 nave mid           */
    B_  "\\",      /* 11 nave dir           */
    G_  "+",       /* 12 PU vida            */
    C_  "o",       /* 13 PU escudo          */
    Y_  "$",       /* 14 PU gold            */
    M_  "T",       /* 15 PU turbo           */
    M_  "[",       /* 16 boss esq           */
    M_  "]",       /* 17 boss dir           */
    M_  "<",       /* 18 boss HP esq        */
    M_  ">",       /* 19 boss HP dir        */
    R_  "=",       /* 20 HP barra           */
    DIM " ",       /* 21 HP barra vazia     */
};

/* Buffer de saida: toda a tela e construida aqui antes de fwrite */
/* 60 cols * 22 rows * ~20 bytes ANSI + bordas + HUD = ~32KB safe */
char   obuf[65536];
int    olen;

Ship   ship;
Bullet bul[MAXB];
Enemy  ene[MAXE];
Pup    pup[MAXP];
int    starX[NSTARS], starY[NSTARS];

int  edir  = 1;  /* direcao inimigos */
int  alive = 0;
int  pcd   = 0;  /* cooldown tiro jogador (ms) */
int  eShot = 0;  /* timer tiro inimigos (ms)   */
int  eMove = 0;  /* acumulador ms p/ mover bloco */
bool running = true, dead = false;

LARGE_INTEGER perfFreq;  /* frequencia do contador de alta resolucao */

/* ================================================================
   TIMER de alta resolucao (ms)
   ================================================================ */
/* Retorna ms absolutos desde o inicio do processo */
double nowMs() {
    LARGE_INTEGER cnt;
    QueryPerformanceCounter(&cnt);
    return (double)cnt.QuadPart * 1000.0 / (double)perfFreq.QuadPart;
}

/* ================================================================
   INPUT via GetAsyncKeyState — detecta tecla SEGURADA em real-time
   Nao precisa de buffer; funciona frame a frame.
   ================================================================ */
bool keyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

/* Verifica Q ou ESC uma vez por frame (sem repeat) */
bool quitPressed() {
    if (!_kbhit()) return false;
    int c = _getch();
    if (c == 'q' || c == 'Q' || c == 27) return true;
    if (c == 0 || c == 0xE0) _getch(); /* consome prefixo de seta */
    return false;
}

/* ================================================================
   TERMINAL HELPERS
   ================================================================ */
void cls()     { system("cls"); }
void hideCur() { printf("\033[?25l"); fflush(stdout); }
void showCur() { printf("\033[?25h"); fflush(stdout); }

/* ================================================================
   FRAMEBUFFER — operacoes basicas
   ================================================================ */
void fbClear() {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            { fb[y][x].ch = ' '; fb[y][x].color = 0; }
}

/* Escreve celula no framebuffer com verificacao de limites */
void fbSet(int x, int y, char ch, int color) {
    if (x >= 0 && x < W && y >= 0 && y < H)
        { fb[y][x].ch = ch; fb[y][x].color = color; }
}

/* ================================================================
   MONTAGEM DO FRAME — acumula tudo em obuf, depois fwrite 1x
   ================================================================ */

/* Macro que acrescenta string literal ao buffer de saida */
#define OA(s) do { \
    const char *_s = (s); \
    int _l = (int)strlen(_s); \
    memcpy(obuf + olen, _s, _l); \
    olen += _l; \
} while(0)

/* Macro para caracter unico */
#define OC(c) do { obuf[olen++] = (c); } while(0)

/* Encerra a string de saida e envia tudo de uma vez */
void flushFrame() {
    obuf[olen] = '\0';
    /* fwrite: envia TUDO em uma chamada de sistema — sem flickering */
    fwrite(obuf, 1, olen, stdout);
    fflush(stdout);
    olen = 0;
}

/* Adiciona o codigo de cor correto ao buffer e o caractere */
void renderCell(int x, int y) {
    Cell *c = &fb[y][x];
    if (c->color == 0) { OC(' '); return; }  /* otimiza espaco */

    /* Converte cor para codigo ANSI inline */
    switch (c->color) {
        case 1:  OA(DIM); break;
        case 2:  OA(G_);  break;
        case 3:  OA(Y_);  break;
        case 4:  OA(R_);  break;
        case 5:  OA(M_);  break;
        case 7:  OA(C_);  break;
        case 8:  OA(R_);  break;
        case 9:  case 10: case 11: OA(B_); break;
        case 12: OA(G_);  break;
        case 13: OA(C_);  break;
        case 14: OA(Y_);  break;
        case 15: OA(M_);  break;
        case 16: case 17: OA(M_); break;
        case 18: case 19: OA(M_); break;
        case 20: OA(R_);  break;
        case 21: OA(DIM); break;
        default: break;
    }
    OC(c->ch);
    OA(RST);
}

/* render: monta framebuffer → gera obuf → fwrite unico */
void render() {
    /* --- Limpa e popula framebuffer --- */
    fbClear();

    /* Fundo estrelado */
    for (int i = 0; i < NSTARS; i++)
        fbSet(starX[i], starY[i], '.', 1);

    /* Inimigos */
    const char eniCh[] = { 'v', 'W', 'M', '@' };
    const int  eniCl[] = {   2,   3,   4,   5  };
    for (int i = 0; i < MAXE; i++) {
        if (!ene[i].on) continue;
        fbSet(ene[i].x, ene[i].y, eniCh[ene[i].type], eniCl[ene[i].type]);
        if (ene[i].type == BOSS) {
            fbSet(ene[i].x - 1, ene[i].y, '[', 16);
            fbSet(ene[i].x + 1, ene[i].y, ']', 17);
            /* Barra de HP acima do boss */
            fbSet(ene[i].x - 4, ene[i].y - 1, '<', 18);
            fbSet(ene[i].x + 4, ene[i].y - 1, '>', 19);
            int bar = (ene[i].hp * 7 + ene[i].maxHp - 1) / ene[i].maxHp;
            for (int b = 0; b < 7; b++)
                fbSet(ene[i].x - 3 + b, ene[i].y - 1,
                      b < bar ? '=' : ' ', b < bar ? 20 : 21);
        }
    }

    /* Power-ups */
    const char pupCh[] = { '+', 'o', '$', 'T' };
    const int  pupCl[] = {  12,  13,  14,  15  };
    for (int i = 0; i < MAXP; i++)
        if (pup[i].on) fbSet(pup[i].x, pup[i].y, pupCh[pup[i].type], pupCl[pup[i].type]);

    /* Projeteis */
    for (int i = 0; i < MAXB; i++)
        if (bul[i].on) fbSet(bul[i].x, bul[i].y, bul[i].foe ? '*' : '|', bul[i].foe ? 8 : 7);

    /* Nave (pisca durante i-frames) */
    if (ship.ifr % 6 < 4) {
        fbSet(ship.x - 1, ship.y,  '/',  9);
        fbSet(ship.x,     ship.y,  '^', 10);
        fbSet(ship.x + 1, ship.y, '\\', 11);
    }

    /* --- Gera string de saida: cursor home + bordas + celulas --- */
    olen = 0;
    OA("\033[H");  /* move cursor para (0,0) sem limpar tela = sem flickering */

    /* Borda superior + indicador de wave */
    OA(C_ "+" RST);
    for (int x = 0; x < W; x++) OA(C_ "-" RST);
    char tmp[64];
    sprintf(tmp, C_ "+" RST "  " WH "WAVE %02d" RST "\n", ship.wave);
    OA(tmp);

    /* Linhas da arena */
    for (int y = 0; y < H; y++) {
        OA(C_ "|" RST);
        for (int x = 0; x < W; x++)
            renderCell(x, y);
        OA(C_ "|" RST "\n");
    }

    /* Borda inferior */
    OA(C_ "+" RST);
    for (int x = 0; x < W; x++) OA(C_ "-" RST);
    OA(C_ "+" RST "\n");

    /* HUD — HP, escudo, ouro, score */
    OA(WH " HP:" RST);
    for (int i = 0; i < ship.hpMax; i++) {
        if (i < ship.hp) { OA(R_); OC('H'); OA(RST); }
        else             { OA(DIM); OC('.'); OA(RST); }
    }
    if (ship.spMax > 0) {
        OA(WH "  SP:" RST);
        for (int i = 0; i < ship.spMax; i++) {
            if (i < ship.sp) { OA(B_); OC('S'); OA(RST); }
            else             { OA(DIM); OC('.'); OA(RST); }
        }
    }
    sprintf(tmp, Y_ "  $%-5d" RST, ship.gold);   OA(tmp);
    sprintf(tmp, WH " SCORE:%-8ld" RST, ship.score); OA(tmp);
    OA(DIM "  [A/D] mover  [SPC] atirar  [Q] sair\033[K" RST "\n");
    OA("\033[J");  /* apaga qualquer lixo abaixo do HUD */

    flushFrame();  /* UMA chamada de sistema envia tudo */
}

/* ================================================================
   INICIALIZACAO
   ================================================================ */
void initShip() {
    ship.x     = W / 2;
    ship.y     = H - 2;
    ship.hpMax = 3 + ship.lHp * 2;
    ship.hp    = ship.hpMax;
    ship.spMax = ship.lSp * 3;
    ship.sp    = ship.spMax;
    ship.spd   = (ship.lSpd >= 3) ? 2 : 1;
    ship.rof   = 300 - ship.lRof * 55;  /* ms: 300..80 */
    if (ship.rof < 80) ship.rof = 80;
    ship.dmg   = 1 + ship.lDmg;
    ship.ifr   = 0;
}

void genStars() {
    for (int i = 0; i < NSTARS; i++) {
        starX[i] = rand() % W;
        starY[i] = rand() % (H - 2);
    }
}

void clearBullets() { for (int i = 0; i < MAXB; i++) bul[i].on = false; }
void clearPups()    { for (int i = 0; i < MAXP; i++) pup[i].on = false; }

void spawnWave(int w) {
    for (int i = 0; i < MAXE; i++) ene[i].on = false;
    clearBullets(); clearPups();
    edir = 1; eMove = 0; eShot = 0; pcd = 0; alive = 0;

    if (w > 0 && w % 5 == 0) {  /* Boss a cada 5 waves */
        ene[0] = { W/2, 4, BOSS, 10 + w*3, 10 + w*3, 500*w, true };
        alive = 1; return;
    }

    int rows = 2 + w / 2; if (rows > 5) rows = 5;
    int cols = 5 + w;     if (cols > 9) cols = 9;
    int idx  = 0;
    for (int r = 0; r < rows && idx < MAXE; r++) {
        for (int cc = 0; cc < cols && idx < MAXE; cc++) {
            Enemy *e = &ene[idx++];
            e->on = true;
            e->x  = 3 + cc * 5;
            e->y  = 1 + r * 2;
            if (r == 0) { e->type=SCOUT; e->maxHp=1;        e->pts=10*(1+w/3); }
            else if (r==1){ e->type=FIGHT; e->maxHp=2;      e->pts=20*(1+w/3); }
            else           { e->type=BOMB;  e->maxHp=2+w/2; e->pts=40*(1+w/3); }
            e->hp = e->maxHp; alive++;
        }
    }
}

/* ================================================================
   LOGICA
   ================================================================ */
void fire(int x, int y, int dy, int dmg, bool foe) {
    for (int i = 0; i < MAXB; i++) {
        if (!bul[i].on) {
            bul[i] = { x, y, dy, dmg, true, foe };
            return;
        }
    }
}

void tryDropPup(int x, int y) {
    if (rand() % 100 >= 30) return;
    for (int i = 0; i < MAXP; i++) {
        if (!pup[i].on) {
            pup[i] = { x, y, rand() % 4, 300, true };
            return;
        }
    }
}

void hurtShip(int d) {
    if (ship.ifr > 0) return;
    if (ship.sp > 0) { ship.sp -= d; if (ship.sp < 0) { ship.hp += ship.sp; ship.sp = 0; } }
    else ship.hp -= d;
    ship.ifr = 25;
    if (ship.hp <= 0) { ship.hp = 0; dead = true; running = false; }
}

/* ================================================================
   UPDATE — recebe delta em ms desde o ultimo frame
   ================================================================ */

/* Intervalo (ms) para mover o bloco de inimigos.
   Acelera conforme ficam menos — mecanica classica Space Invaders */
int moveInterval() {
    int total = MAXE;
    int base  = 600 - ship.wave * 30;
    if (base < 120) base = 120;
    /* quanto menos inimigos, mais rapido */
    int ratio = alive * 100 / (total > 0 ? total : 1);
    int iv = base * ratio / 100;
    if (iv < 60) iv = 60;
    return iv;
}

void update(double dt) {
    /* --- Cooldowns em ms --- */
    if (pcd > 0)   pcd   -= (int)dt;
    if (ship.ifr > 0) ship.ifr--;

    /* --- INPUT (teclas seguradas) --- */
    if (keyDown('A') || keyDown(VK_LEFT)) {
        ship.x -= ship.spd;
        if (ship.x < 2) ship.x = 2;
    }
    if (keyDown('D') || keyDown(VK_RIGHT)) {
        ship.x += ship.spd;
        if (ship.x > W - 3) ship.x = W - 3;
    }
    if (keyDown(VK_SPACE) && pcd <= 0) {
        fire(ship.x, ship.y - 1, -1, ship.dmg, false);
        pcd = ship.rof;
    }

    /* --- Projeteis --- */
    /* Cada bala move a cada 50ms — independente do framerate */
    static double bulTimer = 0;
    bulTimer += dt;
    if (bulTimer >= 50.0) {
        bulTimer = 0;
        for (int i = 0; i < MAXB; i++) {
            if (!bul[i].on) continue;
            bul[i].y += bul[i].dy;
            if (bul[i].y < 0 || bul[i].y >= H) { bul[i].on = false; continue; }

            if (!bul[i].foe) {  /* bala do jogador vs inimigos */
                for (int j = 0; j < MAXE; j++) {
                    if (!ene[j].on) continue;
                    bool hit = (ene[j].type == BOSS)
                             ? (abs(bul[i].x - ene[j].x) <= 1 && bul[i].y == ene[j].y)
                             : (bul[i].x == ene[j].x && bul[i].y == ene[j].y);
                    if (hit) {
                        ene[j].hp -= bul[i].dmg; bul[i].on = false;
                        if (ene[j].hp <= 0) {
                            ene[j].on = false; alive--;
                            if (alive < 0) alive = 0;
                            ship.score += ene[j].pts;
                            ship.gold  += ene[j].pts / 10;
                            tryDropPup(ene[j].x, ene[j].y);
                        }
                        break;
                    }
                }
            } else {  /* bala inimiga vs nave */
                if (abs(bul[i].x - ship.x) <= 1 && bul[i].y == ship.y) {
                    hurtShip(bul[i].dmg); bul[i].on = false;
                }
            }
        }
    }

    if (alive <= 0) return;

    /* --- Tiro dos inimigos --- */
    eShot -= (int)dt;
    if (eShot <= 0) {
        int base = 1800 - ship.wave * 120;
        if (base < 400) base = 400;
        eShot = base + rand() % 500;
        int pool[MAXE]; int n = 0;
        for (int i = 0; i < MAXE; i++) if (ene[i].on) pool[n++] = i;
        if (n > 0) {
            int idx = pool[rand() % n];
            fire(ene[idx].x, ene[idx].y + 1, 1, 1, true);
        }
    }

    /* --- Movimento em bloco dos inimigos --- */
    eMove += (int)dt;
    int iv = moveInterval();
    if (eMove >= iv) {
        eMove = 0;
        /* Verifica colisao com parede */
        bool wall = false;
        for (int i = 0; i < MAXE; i++) {
            if (!ene[i].on) continue;
            int nx = ene[i].x + edir;
            bool borda = (ene[i].type == BOSS)
                       ? (nx - 1 <= 0 || nx + 1 >= W - 1)
                       : (nx <= 0     || nx     >= W - 1);
            if (borda) { wall = true; break; }
        }
        if (wall) {
            edir = -edir;
            for (int i = 0; i < MAXE; i++) {
                if (!ene[i].on) continue;
                ene[i].y++;
                if (ene[i].y >= ship.y) { dead = true; running = false; return; }
            }
        } else {
            for (int i = 0; i < MAXE; i++) if (ene[i].on) ene[i].x += edir;
        }
    }

    /* --- Power-ups --- */
    for (int i = 0; i < MAXP; i++) {
        if (!pup[i].on) continue;
        pup[i].ttl--;
        if (pup[i].ttl <= 0) { pup[i].on = false; continue; }
        if (abs(pup[i].x - ship.x) <= 1 && pup[i].y == ship.y) {
            switch (pup[i].type) {
                case PU_HP:   ship.hp++; if(ship.hp>ship.hpMax) ship.hp=ship.hpMax; break;
                case PU_SP:   ship.sp = ship.spMax; break;
                case PU_GOLD: ship.gold += 30; break;
                case PU_HASTE:pcd = 0; break;
            }
            pup[i].on = false;
        }
    }
}

/* ================================================================
   TELAS ESPECIAIS
   ================================================================ */
void showTitle() {
    cls(); showCur();
    printf(C_ "\n  +--------------------------------------------------+\n");
    printf(C_ "  |" M_ "                                                  " C_ "|\n");
    printf(C_ "  |" M_ "    ___  ___  ____ __  __  ___                   " C_ "|\n");
    printf(C_ "  |" M_ "   / __||   \\/ ___||  \\/  |/ _ \\                 " C_ "|\n");
    printf(C_ "  |" M_ "  | |   | |) |\\___ \\| |\\/| | | | |               " C_ "|\n");
    printf(C_ "  |" M_ "  | |__ | __/ ___) | |  | | |_| |               " C_ "|\n");
    printf(C_ "  |" M_ "   \\___||_|  |____/|_|  |_|\\___/                " C_ "|\n");
    printf(C_ "  |" Y_ "       D E F E N D E R   v2.0                   " C_ "|\n");
    printf(C_ "  +--------------------------------------------------+\n\n" RST);

    printf(WH "  Inimigos:\n" RST);
    printf("    " G_ "[v]" WH " Scout   " DIM "1HP " RST "  " Y_ "[W]" WH " Fighter  " DIM "2HP\n" RST);
    printf("    " R_ "[M]" WH " Bomber  " DIM "3+HP" RST "  " M_ "[@]" WH " Boss  " DIM "a cada 5 waves!\n\n" RST);
    printf(WH "  Power-ups:" RST "  " G_ "[+]" WH "vida  " C_ "[o]" WH "escudo  " Y_ "[$]" WH "ouro  " M_ "[T]" WH "turbo\n\n" RST);
    printf(WH "  Controles:\n" RST);
    printf("    " G_ "[A][D]" WH " ou setas — mover\n" RST);
    printf("    " G_ "[ESPACO]" WH "        — atirar (pode segurar!)\n" RST);
    printf("    " R_ "[Q][ESC]" WH "        — sair\n\n" RST);
    printf(C_ "  Pressione ENTER ou ESPACO para comecar...\n" RST);
    fflush(stdout);
    int ch; do { ch = _getch(); } while (ch != '\r' && ch != '\n' && ch != ' ');
    hideCur();
}

void upgradeMenu() {
    showCur();
    const char *names[] = {
        "VIDA       +2 HP maximo",
        "ESCUDO     +3 SP maximo",
        "VELOCIDADE +1 cols/passo",
        "CADENCIA   tiro mais rapido",
        "PODER      +1 dano/bala"
    };
    int *lvs[] = { &ship.lHp, &ship.lSp, &ship.lSpd, &ship.lRof, &ship.lDmg };
    cls();
    printf(C_ "\n  +--------------------------------------------+\n");
    printf(C_ "  |" Y_ "        === MENU DE UPGRADES ===           " C_ "|\n");
    printf(C_ "  +--------------------------------------------+\n\n" RST);
    printf(Y_ "  Creditos : $%d\n" RST, ship.gold);
    printf(WH "  Score    : %ld\n" RST,  ship.score);
    printf(WH "  Wave     : %d\n\n" RST, ship.wave);

    bool loop = true;
    while (loop) {
        printf(WH "  [1-5] comprar  [0] proxima wave\n\n" RST);
        for (int i = 0; i < 5; i++) {
            int lv = *lvs[i], price = BASE_PRICE + lv * 15;
            if (lv >= 4) printf(DIM "  [%d] %s  MAX\n" RST, i+1, names[i]);
            else {
                const char *pc = ship.gold >= price ? G_ : R_;
                printf(WH "  [%d]" RST " %-28s " Y_ "Lv%d" RST " -> " Y_ "Lv%d" RST "  %s$%d\n" RST,
                       i+1, names[i], lv, lv+1, pc, price);
            }
        }
        printf("\n> "); fflush(stdout);
        int ch; do { ch = _getch(); } while (ch == '\r' || ch == '\n');
        if (ch == '0') break;
        int opt = ch - '1';
        if (opt < 0 || opt > 4) { printf(DIM "  Use 1-5 ou 0.\n\n" RST); continue; }
        int lv = *lvs[opt], price = BASE_PRICE + lv * 15;
        if (lv >= 4)           { printf(R_ "  Ja e nivel maximo!\n\n" RST); continue; }
        if (ship.gold < price) { printf(R_ "  Creditos insuficientes ($%d)!\n\n" RST, price); continue; }
        ship.gold -= price; (*lvs[opt])++;
        printf(G_ "  OK! Nivel %d -> %d\n\n" RST, lv, lv+1);
    }
    hideCur();
}

void showGameOver() {
    showCur(); cls();
    printf(R_ "\n\n  +--------------------------------------+\n");
    printf(R_ "  |" WH "            GAME  OVER                " R_ "|\n");
    printf(R_ "  +--------------------------------------+\n\n" RST);
    printf(WH "  Pontuacao    : " Y_ "%ld\n"   RST, ship.score);
    printf(WH "  Waves        : " Y_ "%d\n"    RST, ship.wave - 1);
    printf(WH "  Creditos     : " Y_ "$%d\n\n" RST, ship.gold);
    if (ship.wave > 5) printf(G_ "  Parabens! Voce chegou longe!\n\n" RST);
    printf(C_ "  Qualquer tecla para sair..." RST "\n");
    fflush(stdout); _getch();
}

/* ================================================================
   MAIN — loop com delta-time real
   ================================================================ */
int main() {
    QueryPerformanceFrequency(&perfFreq);  /* inicia contador de alta resolucao */
    enableAnsi();
    srand((unsigned)time(0));

    memset(&ship, 0, sizeof(ship));
    ship.wave = 1;

    showTitle();
    genStars();
    cls();
    initShip();
    spawnWave(ship.wave);

    double prev = nowMs();

    /* ═══════════════════════════════════════════════════════
       LOOP PRINCIPAL com delta-time (ms)
       Cada iteracao:
         1. Calcula dt = tempo real desde ultimo frame
         2. Checa Q/ESC para sair
         3. Atualiza logica passando dt
         4. Renderiza (framebuffer → obuf → fwrite unico)
         5. Dorme o tempo restante para manter ~60 FPS
       ═══════════════════════════════════════════════════════ */
    while (running) {
        double now = nowMs();
        double dt  = now - prev;
        prev = now;
        if (dt > 50) dt = 50;  /* cap: evita salto grande apos alt-tab */

        /* Verifica saida */
        if (quitPressed()) { running = false; break; }

        update(dt);      /* logica com delta-time real */
        render();        /* framebuffer → 1 fwrite     */

        /* Wave concluida */
        if (alive <= 0 && !dead) {
            Sleep(300);
            upgradeMenu();
            ship.wave++;
            initShip();
            spawnWave(ship.wave);
            cls(); prev = nowMs();
        }

        /* Limita a ~60 FPS: calcula quanto tempo sobrou no frame */
        double elapsed = nowMs() - prev + (nowMs() - now);
        int    toSleep = 16 - (int)elapsed;   /* 16ms = 1/60s */
        if (toSleep > 0) Sleep(toSleep);
    }

    showGameOver();
    return 0;
}