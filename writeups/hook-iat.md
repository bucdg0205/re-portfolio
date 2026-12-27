# IAT hook — interceptando uma função pela tabela de imports

Como fazer o código de um processo chamar o **nosso** no lugar de uma função
importada, trocando um ponteiro na Import Address Table (IAT). Alvo de treino próprio,
hook instalado de dentro por uma DLL injetada.

## Contexto
Quando um programa chama uma API (ex.: `Sleep`), não salta direto para o código da
função: salta para um ponteiro guardado na IAT, que o loader preencheu com o
endereço real. Se trocarmos esse ponteiro, controlamos a chamada — sem alterar
nenhuma instrução.

## Passo a passo
1. Da DLL injetada, `GetModuleHandleA(NULL)` dá a base do executável alvo.
2. Navega o PE: `IMAGE_DOS_HEADER` → `IMAGE_NT_HEADERS` →
   `DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT]`.
3. Para cada descriptor de import, percorre dois arrays paralelos:
   - INT (`OriginalFirstThunk`): os nomes das funções.
   - IAT (`FirstThunk`): os ponteiros usados em runtime.
4. Acha o nome `Sleep`; no slot correspondente da IAT:
   `VirtualProtect` (gravável) → salva o original → escreve o nosso ponteiro → restaura.
5. O hook (`hookedSleep`) registra a chamada e repassa ao ponteiro original salvo —
   chamar o slot causaria recursão; chamar o original salvo não.

## Resultado observado
Injetando a DLL no alvo (PID 29684):
```
IAT hook em Sleep: INSTALADO
hookedSleep: Sleep(1000) interceptada no PID 29684   (x4, uma por iteração)
```
O laço do alvo continuou normal (o hook repassou à Sleep real), e cada chamada
passou pelo nosso código — hook confirmado.

## Comparação de técnicas
- **IAT**: simples e estável; só pega funções importadas por nome.
- **VMT**: troca ponteiro em vtable; ideal para interfaces C++ (render D3D/OpenGL),
  base de overlays/ESP.
- **Inline/trampoline**: reescreve o prólogo da função com um salto; pega qualquer
  função, mas exige realocar as instruções deslocadas (mais delicado).

## Aplicação real
Hook no `Present`/`EndScene` (render) → desenhar overlay/ESP. Hook em função de
lógica → alterar dano, munição, recoil. A mecânica é a mesma vista aqui.
