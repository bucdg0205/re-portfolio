# ESP em D3D11: as peças e o que dá para provar

Montar um ESP é juntar quatro coisas: achar os inimigos (offsets), achar a câmera
(matriz), projetar para a tela (w2s) e desenhar (render hook). Este write-up mostra
como as peças do portfólio se encaixam — e separa com honestidade o verificável do
não verificável.

## As quatro peças
1. **Posições dos inimigos** — ler struct/offsets do jogo (ver `memreader`).
2. **Matriz view-projection** — achar por assinatura de bytes (ver `aobscan`).
3. **Projeção** — `WorldToScreen` leva mundo → pixel (ver `w2s`), e
   `esp_box_from_world` monta o retângulo a partir de pés+cabeça.
4. **Desenho** — hook em `Present` (VMT) e desenhar o overlay por frame (ver `vmthook`).

## Resolver o ponteiro de Present sem o jogo
Não existe um endereço fixo de `Present`: ele está na vtable da interface. O truque é
criar um device+swapchain D3D11 **próprio** (dummy), ler a vtable do swapchain e pegar
`vtable[8]` (Present). O mesmo ponteiro vale para o swapchain do jogo, porque a vtable
é compartilhada pela implementação do DXGI. Daí é só VMT swap.

## O que foi comprovado
- Geometria do box (`esp_box_from_world`): testes com saídas à mão passam.
- Hook de `Present`: num device D3D11 de hardware real, `Present` chamado 5x e
  interceptado 5x. O desvio por frame funciona.

## O que não foi comprovado (e por quê)
- Desenhar as caixas no backbuffer. Isso só se vê rodando dentro de um jogo com GPU e
  olhando a tela. Entregar "funciona" aqui seria inventar. Então o desenho ficou como
  **ponto de integração documentado** em `hooked_Present`: obter o RTV do backbuffer e
  desenhar (ImGui ou D3D cru) com as coordenadas de `esp_box_from_world`.

## A lição (a que mais vale)
Separar a conta (determinística, testável à parte) do efeito visual (só verificável no
jogo) é o que torna um ESP depurável: quando a caixa sai no lugar errado, você sabe se
o erro está no dado (RE), na conta (w2s/box) ou no desenho — porque as duas primeiras
já foram provadas isoladas.
