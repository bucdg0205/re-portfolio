# esp — hook de Present (D3D11) + geometria de ESP

Junta as peças de um ESP: o **VMT hook em `IDXGISwapChain::Present`** (roda a cada
frame) e a **geometria do box** (função pura que posiciona a caixa a partir da
posição 3D do alvo). Separa com honestidade o que é verificável do que não é.

## Arquivos
- `esp_box.h` — `esp_box_from_world()`: projeta pés e cabeça via `w2s` e devolve o
  retângulo 2D. Função pura.
- `w2s.h` — world-to-screen (cópia do projeto `w2s`).
- `test_esp_box.c` — 3 testes com saídas calculadas à mão.
- `present_hook.cpp` — cria device/swapchain D3D11, resolve `Present` (índice 8 da
  vtable de `IDXGISwapChain`), faz o VMT hook e comprova que intercepta.

## O que está VERIFICADO
- `test_esp_box` — geometria do box (frente, mais longe, atrás=rejeitado): **passa**.
- `present_hook` — num device D3D11 **de hardware real**: hook instalado no índice 8,
  `Present` chamado 5x e interceptado 5x. O hook de `Present` dispara de verdade.

## O que NÃO está verificado (precisa de alvo gráfico + ver a tela)
- Desenhar as caixas no backbuffer. O ponto de integração está marcado em
  `hooked_Present`: obter o RTV do backbuffer e desenhar (ImGui ou D3D cru) usando
  `esp_box_from_world()` por inimigo. Não dá para comprovar pixels nesta sessão, então
  foi deixado como ponto de integração documentado, não como código "pronto" falso.

## Build
```
cl /nologo /W4 test_esp_box.c
cl /nologo /EHsc present_hook.cpp d3d11.lib dxgi.lib user32.lib
```

## Índice 8 de Present
Vtable de `IDXGISwapChain`: IUnknown (0 QueryInterface, 1 AddRef, 2 Release),
IDXGIObject (3-6), IDXGIDeviceSubObject (7 GetDevice), IDXGISwapChain
(**8 Present**, 9 GetBuffer, ...).

## Uso num cheat real
`present_hook` vai numa DLL injetada (ver `../inject`) no processo do jogo; o hook no
`Present` do jogo roda por frame e desenha o overlay. As posições dos inimigos vêm
dos offsets/estruturas (ver `memreader`), e a matriz view-projection é achada por
assinatura (ver `aobscan`).
