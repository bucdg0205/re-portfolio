/* Teste isolado da funcao WorldToScreen (sem o jogo).
 * Usa uma matriz view-projection simples e conhecida, para que as saidas
 * esperadas possam ser calculadas a mao e conferidas.
 *
 * Matriz (row-major, vp[linha*4+coluna]):
 *   linha0 = (1,0,0,0) -> clipX = x
 *   linha1 = (0,1,0,0) -> clipY = y
 *   linha2 = (0,0,0,0) -> (nao usada)
 *   linha3 = (0,0,1,0) -> w = z
 * Ou seja, projecao pinhole simples: screenX = W/2*(1 + x/z), screenY = H/2*(1 - y/z).
 *
 * Build: cl /nologo /W4 test_w2s.c
 */
#include <stdio.h>
#include <math.h>
#include "w2s.h"

static const float VP[16] = {
    1,0,0,0,
    0,1,0,0,
    0,0,0,0,
    0,0,1,0
};

static int falhas = 0;

static void checa(const char* nome, bool vis, int esperaVis,
                  float x, float y, float ex, float ey) {
    if ((int)vis != esperaVis) {
        printf("[FALHA] %s: visivel=%d, esperado=%d\n", nome, (int)vis, esperaVis);
        falhas++;
        return;
    }
    if (!esperaVis) { printf("[ok]    %s: rejeitado (atras da camera), como esperado\n", nome); return; }
    float dx = fabsf(x - ex), dy = fabsf(y - ey);
    if (dx > 0.01f || dy > 0.01f) {
        printf("[FALHA] %s: (%.2f,%.2f), esperado (%.2f,%.2f)\n", nome, x, y, ex, ey);
        falhas++;
    } else {
        printf("[ok]    %s: (%.2f,%.2f)\n", nome, x, y);
    }
}

int main(void) {
    const int W = 1920, H = 1080;
    float sx = 0, sy = 0;
    bool v;

    v = WorldToScreen(VP, 0, 0, 10, W, H, &sx, &sy);
    checa("centro (0,0,10)", v, 1, sx, sy, 960.0f, 540.0f);

    v = WorldToScreen(VP, 5, 0, 10, W, H, &sx, &sy);   /* x/z = 0.5 */
    checa("direita (5,0,10)", v, 1, sx, sy, 1440.0f, 540.0f);

    v = WorldToScreen(VP, 0, 5, 10, W, H, &sx, &sy);   /* y/z = 0.5, Y invertido */
    checa("cima (0,5,10)", v, 1, sx, sy, 960.0f, 270.0f);

    v = WorldToScreen(VP, -5, -5, 10, W, H, &sx, &sy); /* canto inf-esq */
    checa("inf-esq (-5,-5,10)", v, 1, sx, sy, 480.0f, 810.0f);

    v = WorldToScreen(VP, 0, 0, -10, W, H, &sx, &sy);  /* atras da camera */
    checa("atras (0,0,-10)", v, 0, 0, 0, 0, 0);

    v = WorldToScreen(VP, 0, 0, 0, W, H, &sx, &sy);    /* w=0 */
    checa("w=0 (0,0,0)", v, 0, 0, 0, 0, 0);

    printf("\n%s (%d falha(s))\n", falhas == 0 ? "TODOS OS TESTES PASSARAM" : "HOUVE FALHAS", falhas);
    return falhas == 0 ? 0 : 1;
}
