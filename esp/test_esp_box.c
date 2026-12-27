/* Teste isolado da geometria do box de ESP.
 * Mesma matriz do teste do w2s (w = z), para saídas calculáveis à mão.
 * Build: cl /nologo /W4 test_esp_box.c
 */
#include <stdio.h>
#include <math.h>
#include "esp_box.h"

static const float VP[16] = {
    1,0,0,0,
    0,1,0,0,
    0,0,0,0,
    0,0,1,0
};

static int falhas = 0;

static void checa(const char* nome, bool vis, int esperaVis, EspBox b,
                  float ex, float ey, float ew, float eh) {
    if ((int)vis != esperaVis) {
        printf("[FALHA] %s: visivel=%d esperado=%d\n", nome, (int)vis, esperaVis);
        falhas++; return;
    }
    if (!esperaVis) { printf("[ok]    %s: rejeitado, como esperado\n", nome); return; }
    if (fabsf(b.x-ex)>0.01f || fabsf(b.y-ey)>0.01f || fabsf(b.w-ew)>0.01f || fabsf(b.h-eh)>0.01f) {
        printf("[FALHA] %s: (x=%.2f y=%.2f w=%.2f h=%.2f), esperado (%.2f %.2f %.2f %.2f)\n",
               nome, b.x,b.y,b.w,b.h, ex,ey,ew,eh);
        falhas++;
    } else {
        printf("[ok]    %s: x=%.2f y=%.2f w=%.2f h=%.2f\n", nome, b.x,b.y,b.w,b.h);
    }
}

int main(void) {
    const int W=1920, H=1080;
    EspBox b = {0,0,0,0};
    bool v;

    /* pés (0,-5,10) -> y=810 ; cabeça (0,5,10) -> y=270 ; altura 540 ; larg 540*0.5=270
       x = 960 - 135 = 825 */
    v = esp_box_from_world(VP, 0,-5,10, 0,5,10, W, H, 0.5f, &b);
    checa("alvo de frente", v, 1, b, 825.0f, 270.0f, 270.0f, 540.0f);

    /* mais longe (z=20): pés (0,-5,20)->y=540*(1+5/20)=675 ; cabeça (0,5,20)->y=540*(1-0.25)=405
       altura 270 ; larg 135 ; x = 960 - 67.5 = 892.5 */
    v = esp_box_from_world(VP, 0,-5,20, 0,5,20, W, H, 0.5f, &b);
    checa("alvo mais longe", v, 1, b, 892.5f, 405.0f, 135.0f, 270.0f);

    /* atrás da câmera (z negativo) -> rejeitado */
    v = esp_box_from_world(VP, 0,-5,-10, 0,5,-10, W, H, 0.5f, &b);
    checa("alvo atras", v, 0, b, 0,0,0,0);

    printf("\n%s (%d falha(s))\n", falhas==0?"TODOS OS TESTES PASSARAM":"HOUVE FALHAS", falhas);
    return falhas==0?0:1;
}
