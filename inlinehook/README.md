# inlinehook — inline/trampoline hook (x64)

Hook que intercepta **qualquer** função (não só importadas) sobrescrevendo o início
dela com um salto para o nosso código, e usando um **trampolim** para ainda poder
chamar a função original. Alvo próprio de console, 100% verificável.

## Técnica
1. **Patch:** sobrescreve os primeiros bytes da função alvo com `jmp rel32` (5 bytes)
   para o hook. O resto dos bytes roubados vira `NOP`.
2. **Trampolim:** aloca memória executável e copia os bytes originais roubados
   (`STOLEN`), seguidos de um `jmp` **absoluto** (14 bytes) de volta para
   `alvo + STOLEN`. Chamar o trampolim = executar o início original e continuar a
   função.
3. O hook chama o trampolim para obter o comportamento original e então intervém.

`STOLEN` deve ser `>= 5` (tamanho do `jmp rel32`) e cair em **fronteira de instrução**.

## Detalhes de x64 que importam
- **Patch alvo → hook:** `jmp rel32` cabe porque alvo e hook estão no mesmo módulo
  (dentro de ±2GB).
- **Trampolim → alvo:** `jmp` **absoluto** de 64 bits (`FF 25 00000000` + 8 bytes),
  porque a memória alocada pode ficar a mais de 2GB do módulo (rel32 não alcançaria).
- Bytes roubados não podem conter instruções RIP-relativas (quebrariam ao realocar);
  aqui o prólogo é `rsp`-relativo, seguro.

## Este build
Prólogo de `alvo` (confirmado via dumpbin):
```
89 54 24 10   mov [rsp+10h], edx   (4 bytes)
89 4C 24 08   mov [rsp+8],  ecx    (4 bytes)
```
Duas instruções = 8 bytes → `STOLEN = 8`.

## Build e teste
```
cl /nologo /Od inlinehook.c /link /INCREMENTAL:NO
inlinehook.exe
```
Saída esperada:
```
antes do hook : alvo(2,3) = 5
depois do hook: alvo(2,3) = 1005   (5 via trampolim + 1000)
so o trampolim: original_via_tramp(2,3) = 5
```
`/INCREMENTAL:NO` garante que `&alvo` seja a função real, não um thunk de
incremental-link (que teria só 5 bytes e quebraria o STOLEN=8).

## Lugar na trilogia de hooks
IAT (só importadas) → **inline** (qualquer função) → VMT (vtables C++, render D3D).
Este é o mais geral; o trampolim é o conceito-chave que o torna não-destrutivo.
