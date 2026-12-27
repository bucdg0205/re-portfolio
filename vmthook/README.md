# vmthook — VMT hook (vtable)

Troca uma entrada na **vtable** de um objeto C++ pelo nosso código. É a técnica usada
para hookar interfaces COM (como `IDXGISwapChain::Present`, base de overlay/ESP).
Aqui, num objeto próprio com funções virtuais, para comprovar o desvio e a restauração.

## Como funciona
Um objeto C++ com funções virtuais começa (no MSVC) com um ponteiro para a sua
**vtable** — um array de ponteiros de função. Chamar `obj->metodo()` vira
"carregar a vtable, chamar `vtable[indice]`". Trocando `vtable[indice]` por um
ponteiro nosso, toda chamada àquele método passa pelo nosso código.

```c
void** vtable = *(void***)obj;          // 1o membro = ponteiro para a vtable
VirtualProtect(&vtable[i], ...);        // vtable fica em memória só-leitura
orig = vtable[i];                        // salva o original
vtable[i] = meu_hook;                    // desvia
```

## Build e teste
```
cl /nologo /EHsc vmthook.cpp
vmthook.exe
```
Saída esperada:
```
antes do hook : getVida() = 100
   [hook] getVida original = 100; retornando 1
depois do hook: getVida() = 1
restaurado    : getVida() = 100
```

## x64
Um método vira função com `this` no 1º argumento (registrador `rcx`), então o hook
tem assinatura `int(void* self)`. O hook chama o original pelo ponteiro salvo.

## Lugar na trilogia de hooks
IAT (só importadas) → inline (qualquer função) → **VMT** (métodos virtuais / COM).
VMT é o caminho padrão para hookar `Present`/`EndScene` e desenhar overlay — ver
o projeto `esp`.
