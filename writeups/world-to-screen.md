# World-to-screen: a matemática do ESP

Como transformar a posição 3D de um objeto no mundo em um pixel na tela — o cálculo
central de qualquer ESP. Implementado como função pura e validado por teste isolado.

## O problema
O jogo sabe onde o inimigo está em coordenadas de mundo (x, y, z). A tela é 2D. É
preciso projetar o ponto 3D pelo mesmo caminho que a câmera do jogo usa para
rasterizar — e isso está codificado na **matriz view-projection**.

## O cálculo
Com a matriz view-projection (4x4):
1. Multiplica o ponto pela matriz → coordenadas de **clip** (`clipX`, `clipY`, `w`).
2. **Perspective divide**: `ndc = clip / w` → espaço normalizado `-1..1`.
3. Mapeia NDC para pixels:
   - `screenX = largura/2 * (1 + ndcX)`
   - `screenY = altura/2 * (1 - ndcY)`  (Y invertido: a tela cresce para baixo)
4. Se `w <= 0`, o ponto está **atrás da câmera**: não desenhar.

## Convenção importa
Matriz row-major vs column-major, vetor-linha vs vetor-coluna, e o sentido do eixo Y
mudam as fórmulas. Aqui: row-major, vetor-linha × matriz, Y da tela para baixo.
Declarar isso evita o erro clássico de "o ESP aparece espelhado ou de cabeça para
baixo".

## Validação (sem o jogo)
Usando uma matriz simples onde `w = z` (projeção pinhole), as saídas são calculáveis
à mão:

| Ponto (x,y,z) | Esperado (1920x1080) | Resultado |
|---------------|----------------------|-----------|
| (0,0,10)      | (960, 540) centro    | ✓ |
| (5,0,10)      | (1440, 540) direita  | ✓ |
| (0,5,10)      | (960, 270) cima      | ✓ |
| (-5,-5,10)    | (480, 810) inf-esq   | ✓ |
| (0,0,-10)     | rejeitado (atrás)    | ✓ |
| (0,0,0)       | rejeitado (w=0)      | ✓ |

Todos passaram. Por ser função pura, o teste roda em milissegundos, sem jogo nenhum.

## Lição
A parte "perigosa" do ESP (achar a matriz e as posições) é RE; a parte matemática é
determinística e deve ser isolada e testada à parte. Separar os dois torna o ESP
confiável: quando algo aparece no lugar errado, você sabe se o bug é no dado (RE) ou
na conta (matemática), porque a conta já está provada.
