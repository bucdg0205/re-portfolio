# Fechando o ESP: desenhar o box em D3D11 e provar nos pixels

O passo que normalmente fica "no fiado" num tutorial de ESP — o desenho — aqui foi
feito e **verificado**, renderizando offscreen e lendo os pixels de volta.

## Por que offscreen
Um swapchain com janela depende de desktop visível e não dá para inspecionar o
resultado de forma confiável numa sessão automatizada. Renderizar para uma textura
própria (render target offscreen) produz exatamente os mesmos passos de desenho e
permite **ler os pixels de volta** com `CopyResource` + `Map`. Assim o desenho vira
testável.

## O desenho mínimo
Sem ImGui, para o projeto ser autossuficiente:
- um line list com os 4 lados do box (8 vértices) já em NDC;
- um vertex shader passthrough e um pixel shader de cor fixa (verde);
- `Draw(8)` com topologia `LINELIST`.

A conversão pixel→NDC é `ndcX = px/W*2-1`, `ndcY = 1 - py/H*2` (Y para baixo na tela,
para cima em NDC).

## A prova
Depois de desenhar, copia-se o render target para uma textura STAGING, mapeia-se e:
- conta-se os pixels verdes: 239, contra um perímetro esperado de ~240;
- confere-se que há verde ao longo das quatro bordas (com tolerância de 1px, porque a
  rasterização de linha vertical/horizontal do D3D pode deslocar um pixel);
- salva-se um .bmp, convertido para .png, onde o contorno aparece no lugar calculado.

## A pegadinha do 1px
A primeira verificação falhou nas bordas verticais porque eu amostrei o pixel exato
(x=140), mas a linha foi rasterizada em x=139/140 pela regra de saída do D3D. O
desenho estava certo (239 pixels no perímetro); a *checagem* é que era rígida demais.
Corrigi a verificação varrendo cada borda com ±1px — não o desenho. Medir direito faz
parte de não inventar "funciona".

## Onde isso encaixa
Num jogo, esse mesmo desenho roda dentro do hook de `Present` (ver `esp`), mirando o
render target do backbuffer do jogo. As posições vêm dos offsets (`memreader`) e a
matriz, de uma assinatura (`aobscan`). O que antes era "não verificado no jogo" agora
tem a parte de render provada isolada; só a captura dentro de um jogo específico
continua dependente daquele alvo.
