# w2s — world-to-screen (núcleo do ESP)

Função pura que converte uma posição 3D do mundo em coordenada de tela (pixel),
usando a matriz view-projection do jogo. É a base de todo ESP: dada a posição de
um inimigo, diz onde desenhar a caixa/nome/linha.

## Convenção (declarada de propósito)
- Matriz view-projection 4x4 **row-major** em `float[16]`, indexada `vp[linha*4+coluna]`.
- Transformação vetor-linha × matriz (estilo Source/Unreal lido em cheats).
- `clip → NDC` dividindo por `w` (perspective divide).
- Tela: X cresce para a direita, **Y cresce para baixo**.
- Retorna `false` se o ponto está **atrás da câmera** (`w <= eps`) — quem chama não desenha.

Mantida como função pura (sem estado, sem I/O) para ser testável sem o jogo.

## Arquivos
- `w2s.h` — a função `WorldToScreen(...)`.
- `test_w2s.c` — teste isolado com matriz conhecida e saídas calculadas à mão.

## Build e teste
```
cl /nologo /W4 test_w2s.c
test_w2s.exe
```
Saída esperada: `TODOS OS TESTES PASSARAM (0 falha(s))`.

## Casos cobertos pelo teste
- Centro, direita, cima e canto (projeção pinhole com matriz simples `w = z`).
- Atrás da câmera (`z < 0`) → rejeitado.
- Sobre o plano (`w = 0`) → rejeitado.

## Como entra num ESP real
1. Encontrar a matriz view-projection do jogo (análise estática/scan).
2. Para cada inimigo, pegar a posição do mundo (via struct/offsets).
3. `WorldToScreen` → pixel; se `false`, pular (fora de vista).
4. Desenhar no overlay (hook de render) na coordenada retornada.

Este módulo é o passo 3 — isolado e testado. Os passos 1, 2 e 4 vêm dos outros
projetos (offsets/scan, e hook de render).
