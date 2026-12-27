/* esp_box — geometria do box de ESP (função pura, reusa w2s).
 * Dada a posição dos pés e da cabeça do alvo (mundo) e a matriz view-projection,
 * calcula o retângulo 2D na tela. Testável sem jogo.
 */
#ifndef ESP_BOX_H
#define ESP_BOX_H

#include <stdbool.h>
#include "w2s.h"

typedef struct { float x, y, w, h; } EspBox;  /* x,y = canto superior esquerdo */

/* projeta pés e cabeça; altura do box = distância vertical entre eles;
 * largura = altura * widthRatio; centraliza no X projetado da cabeça.
 * retorna false se qualquer ponto está atrás da câmera ou o box é degenerado. */
static inline bool esp_box_from_world(const float vp[16],
                                      float feetX, float feetY, float feetZ,
                                      float headX, float headY, float headZ,
                                      int screenW, int screenH,
                                      float widthRatio, EspBox* out) {
    float fx, fy, hx, hy;
    if (!WorldToScreen(vp, feetX, feetY, feetZ, screenW, screenH, &fx, &fy)) return false;
    if (!WorldToScreen(vp, headX, headY, headZ, screenW, screenH, &hx, &hy)) return false;

    float height = fy - hy;         /* pés embaixo (Y maior), cabeça em cima (Y menor) */
    if (height <= 0.0f) return false;

    float width = height * widthRatio;
    out->x = hx - width * 0.5f;     /* centraliza no X da cabeça */
    out->y = hy;
    out->w = width;
    out->h = height;
    return true;
}

#endif /* ESP_BOX_H */
