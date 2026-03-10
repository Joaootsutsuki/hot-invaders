#pragma once

/* ================================================================
   Terminal
   Responsabilidade: configuração do console Windows, leitura de
   teclas e utilitário de tempo de alta precisão (QPC).
   Todos os métodos são estáticos — não há estado de instância.
   ================================================================ */
class Terminal {
public:
    /* Habilita ANSI e ajusta o tamanho da janela do console */
    static void enableAnsi();

    static void cls();
    static void hideCursor();
    static void showCursor();

    /* Retorna true enquanto a tecla virtual está pressionada (não-bloqueante) */
    static bool keyDown(int vk);

    /* Verifica Q / ESC sem travar o loop principal */
    static bool quitPressed();

    /* Tempo atual em milissegundos usando QueryPerformanceCounter */
    static double nowMs();
};
