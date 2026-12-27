# VMT hook — interceptando métodos virtuais

Como desviar um método virtual de um objeto C++ trocando um ponteiro na sua vtable.
É o caminho padrão para hookar interfaces COM como `IDXGISwapChain::Present`.

## A vtable
Um objeto C++ com funções virtuais começa (no MSVC) com um ponteiro oculto para a
**vtable**: um array de ponteiros, um por método virtual, na ordem de declaração.
`obj->metodo(args)` compila para "ler a vtable de obj, chamar `vtable[indice](obj, args)`".

## O hook
```c
void** vtable = *(void***)obj;   // deref do 1o membro = a vtable
VirtualProtect(&vtable[i], ...); // vtable mora em memória só-leitura
orig = vtable[i];                 // guarda o original
vtable[i] = meu_hook;             // qualquer chamada ao método i vem para cá
```
Nada no código da função é alterado (ao contrário do inline hook); só um ponteiro de
tabela. Restaurar é escrever `orig` de volta.

## Detalhes de x64
Um método é `__thiscall`: o `this` entra no 1º argumento (registrador `rcx`). Então o
hook tem a assinatura da função com um `void* self` a mais na frente, e repassa tudo
ao original pelo ponteiro salvo.

## Verificação
Objeto próprio com `getVida()` virtual:
```
antes : getVida() = 100
depois: getVida() = 1   (hook disparou, chamou original=100, retornou 1)
restaurado: getVida() = 100
```
E no alvo real que importa: hook em `IDXGISwapChain::Present` (índice 8) num device
D3D11 de hardware — `Present` chamado 5x, interceptado 5x. O hook de Present dispara.

## Por que é a base do ESP
`Present` (D3D11/DXGI) ou `EndScene` (D3D9) é chamado uma vez por frame, logo antes de
a imagem ir para a tela. Hookando lá, você desenha por cima de tudo (overlay interno).
O VMT hook é não-destrutivo e estável, por isso é o preferido para render hooks.
