/* world-to-screen: converte um ponto 3D do mundo em coordenada de tela (pixel).
 *
 * CONVENCAO (declarada de proposito):
 *  - Matriz view-projection 4x4 ROW-MAJOR em float[16], indexada vp[linha*4 + coluna].
 *  - Transformacao vetor-linha * matriz (estilo Source/Unreal lido em cheats).
 *  - Clip -> NDC dividindo por w (perspective divide).
 *  - Tela: eixo X cresce para a direita, eixo Y cresce para BAIXO.
 *  - Retorna false se o ponto esta atras da camera (w <= eps): quem chama NAO desenha.
 *
 * Mantida como funcao pura (sem estado, sem I/O) para poder ser testada sem o jogo.
 */
#ifndef W2S_H
#define W2S_H

#include <stdbool.h>

static inline bool WorldToScreen(const float vp[16],
                                 float wx, float wy, float wz,
                                 int screenW, int screenH,
                                 float* outX, float* outY) {
    /* linha 0 e linha 1 dao clipX e clipY; linha 3 da w */
    float clipX = vp[0] * wx + vp[1] * wy + vp[2]  * wz + vp[3];
    float clipY = vp[4] * wx + vp[5] * wy + vp[6]  * wz + vp[7];
    float w     = vp[12] * wx + vp[13] * wy + vp[14] * wz + vp[15];

    if (w < 0.0001f) return false; /* atras da camera ou sobre o plano */

    float invW = 1.0f / w;
    float ndcX = clipX * invW; /* -1 .. 1 */
    float ndcY = clipY * invW;

    *outX = (screenW * 0.5f) * (1.0f + ndcX);
    *outY = (screenH * 0.5f) * (1.0f - ndcY); /* Y invertido: tela cresce para baixo */
    return true;
}

#endif /* W2S_H */
