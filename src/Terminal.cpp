#include "Terminal.h"
#include <cstdio>
#include <cstdlib>
#include <conio.h>
#include <windows.h>

void Terminal::enableAnsi() {
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD  m = 0;
    GetConsoleMode(h, &m);
    SetConsoleMode(h, m | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    COORD      sz = {100, 50};
    SMALL_RECT wr = {0, 0, 79, 34};
    SetConsoleScreenBufferSize(h, sz);
    SetConsoleWindowInfo(h, 1, &wr);
}

void Terminal::cls()        { system("cls"); }
void Terminal::hideCursor() { printf("\033[?25l"); fflush(stdout); }
void Terminal::showCursor() { printf("\033[?25h"); fflush(stdout); }

bool Terminal::keyDown(int vk) {
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

bool Terminal::quitPressed() {
    if (!_kbhit()) return false;
    int c = _getch();
    if (c == 'q' || c == 'Q' || c == 27) return true;
    if (c == 0 || c == 0xE0) _getch();
    return false;
}

double Terminal::nowMs() {
    static LARGE_INTEGER freq = {};
    if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
    LARGE_INTEGER cnt;
    QueryPerformanceCounter(&cnt);
    return (double)cnt.QuadPart * 1000.0 / (double)freq.QuadPart;
}
