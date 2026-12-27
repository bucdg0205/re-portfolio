# Inline (trampoline) hook em x64

Interceptar **qualquer** função reescrevendo o seu início com um salto para código
próprio, mantendo a original chamável por um trampolim. Alvo próprio, verificado.

## Por que inline
- IAT hook só pega funções **importadas por nome**.
- Inline hook pega **qualquer** função (interna do jogo, de qualquer DLL), porque
  age diretamente no código da função, não numa tabela.

## As duas metades

### Patch
Sobrescreve o início da função alvo com `jmp rel32` (5 bytes) apontando para o hook.
Os bytes extras roubados (além de 5) viram `NOP`. A partir daí, qualquer chamada à
função cai no hook.

### Trampolim (o truque que torna não-destrutivo)
Para ainda poder executar a função original, salvamos os bytes sobrescritos num
bloco executável próprio (`VirtualAlloc` com `PAGE_EXECUTE_READWRITE`) e, logo após
eles, colocamos um salto de volta para `alvo + STOLEN`. Chamar o trampolim executa o
início original e segue dentro da função como se nada tivesse mudado.

## Cuidados de x64
- O salto alvo→hook usa `jmp rel32`: só alcança ±2GB. Alvo e hook no mesmo módulo → ok.
- O salto trampolim→alvo usa `jmp` **absoluto** (`FF 25 00000000` + endereço de 8
  bytes), porque a memória alocada pode estar longe demais para rel32.
- `STOLEN` deve cair em **fronteira de instrução** e `>= 5`. Instruções
  RIP-relativas entre os bytes roubados quebrariam ao serem realocadas — aqui o
  prólogo é `rsp`-relativo, seguro.

## Resultado observado
```
antes do hook : alvo(2,3) = 5
depois do hook: alvo(2,3) = 1005   (hook chamou a original via trampolim = 5, +1000)
so o trampolim: original_via_tramp(2,3) = 5
```
Prova as duas coisas: o desvio funciona (resultado mudou) e o trampolim reconstrói a
original (ainda retorna 5).

## Aplicação real
Hook em função de dano → zerar/alterar o dano aplicado. Hook em `Present`/`EndScene`
(render) → desenhar overlay/ESP. O trampolim é o que permite "chamar a original
depois de interceptar", essencial quando você quer observar/alterar sem quebrar o jogo.
