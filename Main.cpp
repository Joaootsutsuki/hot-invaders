/* ================================================================
   cosmo defender v2.0
   compilar: g++ -o cosmo_defender.exe Main.cpp
   ================================================================ */

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <conio.h>
#include <windows.h>

void enableAnsi() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD  m = 0;
    GetConsoleMode(h, &m);
    SetConsoleMode(h, m | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    COORD sz = { 100, 50 };
    SetConsoleScreenBufferSize(h, sz);
    SMALL_RECT wr = { 0, 0, 79, 34 };
    SetConsoleWindowInfo(h, 1, &wr);
}

// constantes
const int W      = 58;
const int H      = 22;
const int MAXB   = 48;
const int MAXE   = 54;
const int NSTARS = 30;

const int SCOUT = 0, FIGHTER = 1, BOMBER = 2;

// cores ansi
#define RST "\033[0m"
#define DIM "\033[2m"
#define R_  "\033[1;31m"
#define G_  "\033[1;32m"
#define Y_  "\033[1;33m"
#define B_  "\033[1;34m"
#define M_  "\033[1;35m"
#define C_  "\033[1;36m"
#define WH  "\033[1;37m"

// structs
struct Ship {
    int  x, y, hp, hpMax;
    long score;
    int  wave;
};

struct Bullet { int x, y, dy, dmg; bool on, foe; };
struct Enemy  { int x, y, type, hp, maxHp, pts; bool on; };

// framebuffer
struct Cell { char ch; int color; };
Cell   fb[H][W];

const char *PAL[] = {
    " ",      // 0 vazio
    DIM ".",  // 1 estrela
    G_  "v",  // 2 scout
    Y_  "W",  // 3 fighter
    R_  "M",  // 4 bomber
    C_  "|",  // 5 bala jogador
    R_  "*",  // 6 bala inimigo
    B_  "/",  // 7 nave esq
    B_  "^",  // 8 nave mid
    B_  "\\", // 9 nave dir
};

char   obuf[65536];
int    olen;

Ship   ship;
Bullet bul[MAXB];
Enemy  ene[MAXE];
int    starX[NSTARS], starY[NSTARS];

int  edir  = 1;
int  alive = 0;
int  pcd   = 0;
int  eShot = 0;
int  eMove = 0;
bool running = true, dead = false;

LARGE_INTEGER perfFreq;

// timer de alta resolução
double nowMs() {
    LARGE_INTEGER cnt;
    QueryPerformanceCounter(&cnt);
    return (double)cnt.QuadPart * 1000.0 / (double)perfFreq.QuadPart;
}

// input
bool keyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

bool quitPressed() {
    if (!_kbhit()) return false;
    int c = _getch();
    if (c == 'q' || c == 'Q' || c == 27) return true;
    if (c == 0 || c == 0xE0) _getch();
    return false;
}

void cls()     { system("cls"); }
void hideCur() { printf("\033[?25l"); fflush(stdout); }
void showCur() { printf("\033[?25h"); fflush(stdout); }

void fbClear() {
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
            { fb[y][x].ch = ' '; fb[y][x].color = 0; }
}

void fbSet(int x, int y, char ch, int color) {
    if (x >= 0 && x < W && y >= 0 && y < H)
        { fb[y][x].ch = ch; fb[y][x].color = color; }
}

#define OA(s) do { \
    const char *_s = (s); \
    int _l = (int)strlen(_s); \
    memcpy(obuf + olen, _s, _l); \
    olen += _l; \
} while(0)

#define OC(c) do { obuf[olen++] = (c); } while(0)

void flushFrame() {
    obuf[olen] = '\0';
    fwrite(obuf, 1, olen, stdout);
    fflush(stdout);
    olen = 0;
}

void renderCell(int x, int y) {
    Cell *c = &fb[y][x];
    if (c->color == 0) { OC(' '); return; }
    OA(PAL[c->color]);
    OC(c->ch);
    OA(RST);
}

void genStars() {
    for (int i = 0; i < NSTARS; i++) {
        starX[i] = rand() % W;
        starY[i] = rand() % H;
    }
}

void initShip() {
    ship.x     = W / 2;
    ship.y     = H - 2;
    ship.hpMax = 5;
    ship.hp    = ship.hpMax;
}

void spawnWave(int wave) {
    for (int i = 0; i < MAXE; i++) ene[i].on = false;
    
    int rows = 3 + wave / 3;
    if (rows > 6) rows = 6;
    int cols = 5 + wave / 2;
    if (cols > 8) cols = 8;
    
    int idx = 0;
    int startX = (W - cols * 4) / 2;
    int startY = 2;
    
    for (int r = 0; r < rows && idx < MAXE; r++) {
        for (int c = 0; c < cols && idx < MAXE; c++) {
            ene[idx].on = true;
            ene[idx].x = startX + c * 4;
            ene[idx].y = startY + r * 2;
            
            if (r == 0) {
                ene[idx].type = BOMBER;
                ene[idx].hp = ene[idx].maxHp = 3;
                ene[idx].pts = 30;
            } else if (r < 3) {
                ene[idx].type = FIGHTER;
                ene[idx].hp = ene[idx].maxHp = 2;
                ene[idx].pts = 20;
            } else {
                ene[idx].type = SCOUT;
                ene[idx].hp = ene[idx].maxHp = 1;
                ene[idx].pts = 10;
            }
            idx++;
        }
    }
    
    alive = idx;
    eShot = 1000;
    eMove = 0;
}

void fire(int x, int y, int dy, int dmg, bool foe) {
    for (int i = 0; i < MAXB; i++) {
        if (!bul[i].on) {
            bul[i].on  = true;
            bul[i].x   = x;
            bul[i].y   = y;
            bul[i].dy  = dy;
            bul[i].dmg = dmg;
            bul[i].foe = foe;
            break;
        }
    }
}

void render() {
    fbClear();
    
    // estrelas
    for (int i = 0; i < NSTARS; i++)
        fbSet(starX[i], starY[i], '.', 1);
    
    // nave do jogador
    fbSet(ship.x - 1, ship.y, '/', 7);
    fbSet(ship.x,     ship.y, '^', 8);
    fbSet(ship.x + 1, ship.y, '\\', 9);
    
    // inimigos
    for (int i = 0; i < MAXE; i++) {
        if (!ene[i].on) continue;
        int c = ene[i].type + 2;
        fbSet(ene[i].x, ene[i].y, PAL[c][0], c);
    }
    
    // balas
    for (int i = 0; i < MAXB; i++) {
        if (!bul[i].on) continue;
        int c = bul[i].foe ? 6 : 5;
        fbSet(bul[i].x, bul[i].y, PAL[c][0], c);
    }
    
    // desenha tudo
    OA("\033[H");
    OA(C_ "+");
    for (int i = 0; i < W; i++) OA("-");
    OA("+\n" RST);
    
    for (int y = 0; y < H; y++) {
        OA(C_ "|" RST);
        for (int x = 0; x < W; x++) renderCell(x, y);
        OA(C_ "|\n" RST);
    }
    
    OA(C_ "+");
    for (int i = 0; i < W; i++) OA("-");
    OA("+\n" RST);
    
    // hud
    char tmp[256];
    sprintf(tmp, WH "  HP:" RST " %d/%d  " Y_ "Score:" RST " %ld  " C_ "Wave:" RST " %d  " 
                 DIM "[Q/ESC] sair\n" RST,
            ship.hp, ship.hpMax, ship.score, ship.wave);
    OA(tmp);
    
    flushFrame();
}

int moveInterval() {
    if (alive <= 0) return 1000;
    int base = 800 - ship.wave * 50;
    if (base < 200) base = 200;
    return base * alive / MAXE;
}

void update(double dt) {
    // input da nave
    if (keyDown(VK_LEFT)  || keyDown('A')) {
        ship.x--;
        if (ship.x < 1) ship.x = 1;
    }
    if (keyDown(VK_RIGHT) || keyDown('D')) {
        ship.x++;
        if (ship.x >= W - 1) ship.x = W - 2;
    }
    
    // tiro do jogador
    pcd -= (int)dt;
    if (keyDown(VK_SPACE) && pcd <= 0) {
        fire(ship.x, ship.y - 1, -1, 1, false);
        pcd = 250;
    }
    
    // movimento das balas
    for (int i = 0; i < MAXB; i++) {
        if (!bul[i].on) continue;
        bul[i].y += bul[i].dy;
        
        if (bul[i].y < 0 || bul[i].y >= H) {
            bul[i].on = false;
            continue;
        }
        
        // colisão bala jogador com inimigo
        if (!bul[i].foe) {
            for (int e = 0; e < MAXE; e++) {
                if (!ene[e].on) continue;
                if (bul[i].x == ene[e].x && bul[i].y == ene[e].y) {
                    bul[i].on = false;
                    ene[e].hp -= bul[i].dmg;
                    if (ene[e].hp <= 0) {
                        ene[e].on = false;
                        ship.score += ene[e].pts;
                        alive--;
                    }
                    break;
                }
            }
        }
        // colisão bala inimiga com jogador
        else {
            if (bul[i].x >= ship.x - 1 && bul[i].x <= ship.x + 1 && bul[i].y == ship.y) {
                bul[i].on = false;
                ship.hp--;
                if (ship.hp <= 0) {
                    dead = true;
                    running = false;
                }
            }
        }
    }
    
    if (alive <= 0) return;
    
    // tiro dos inimigos
    eShot -= (int)dt;
    if (eShot <= 0) {
        int base = 2500 - ship.wave * 150;
        if (base < 600) base = 600;
        eShot = base + rand() % 800;
        int pool[MAXE]; int n = 0;
        for (int i = 0; i < MAXE; i++) if (ene[i].on) pool[n++] = i;
        if (n > 0) {
            int idx = pool[rand() % n];
            fire(ene[idx].x, ene[idx].y + 1, 1, 1, true);
        }
    }
    
    // movimento em bloco dos inimigos
    eMove += (int)dt;
    int iv = moveInterval();
    if (eMove >= iv) {
        eMove = 0;
        bool wall = false;
        for (int i = 0; i < MAXE; i++) {
            if (!ene[i].on) continue;
            int nx = ene[i].x + edir;
            if (nx <= 0 || nx >= W - 1) { wall = true; break; }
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
}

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
    printf("    " R_ "[M]" WH " Bomber  " DIM "3HP\n\n" RST);
    
    printf(WH "  Controles:\n" RST);
    printf("    " G_ "[A][D]" WH " ou setas - mover\n" RST);
    printf("    " G_ "[ESPACO]" WH "        - atirar (pode segurar!)\n" RST);
    printf("    " R_ "[Q][ESC]" WH "        - sair\n\n" RST);
    
    printf(C_ "  Pressione ENTER ou ESPACO para comecar...\n" RST);
    fflush(stdout);
    int ch; do { ch = _getch(); } while (ch != '\r' && ch != '\n' && ch != ' ');
    hideCur();
}

void showGameOver() {
    showCur(); cls();
    printf(R_ "\n\n  +--------------------------------------+\n");
    printf(R_ "  |" WH "            GAME  OVER                " R_ "|\n");
    printf(R_ "  +--------------------------------------+\n\n" RST);
    printf(WH "  Pontuacao    : " Y_ "%ld\n"   RST, ship.score);
    printf(WH "  Waves        : " Y_ "%d\n\n"  RST, ship.wave - 1);
    
    if (ship.wave > 5) printf(G_ "  Parabens! Voce chegou longe!\n\n" RST);
    printf(C_ "  Qualquer tecla para sair..." RST "\n");
    fflush(stdout); _getch();
}

int main() {
    QueryPerformanceFrequency(&perfFreq);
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
    
    // loop principal
    while (running) {
        double now = nowMs();
        double dt  = now - prev;
        prev = now;
        if (dt > 50) dt = 50;
        
        if (quitPressed()) { running = false; break; }
        
        update(dt);
        render();
        
        // wave concluida
        if (alive <= 0 && !dead) {
            Sleep(300);
            ship.wave++;
            initShip();
            spawnWave(ship.wave);
            cls(); prev = nowMs();
        }
        
        // limita a ~60 fps
        double elapsed = nowMs() - prev + (nowMs() - now);
        int    toSleep = 16 - (int)elapsed;
        if (toSleep > 0) Sleep(toSleep);
    }
    
    showGameOver();
    return 0;
}