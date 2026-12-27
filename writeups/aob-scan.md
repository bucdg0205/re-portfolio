# AOB scan com wildcards

Busca por assinatura de bytes (Array Of Bytes) com curingas — a técnica que localiza
uma função ou instrução por um padrão de bytes estável, em vez de um offset fixo que
muda a cada build/atualização do jogo.

## Por que assinatura, não offset
Um offset absoluto quebra quando o jogo atualiza e o código se desloca. Uma
assinatura descreve os *bytes ao redor* de um ponto de interesse; partes que mudam
(endereços relativos, imediatos) viram curinga `??`. Assim a mesma assinatura
reencontra o código mesmo que ele mude de lugar.

## O padrão
Texto em hex com curingas:
```
48 8B ?? 10 FF C8
```
`??` (ou `?`) casa com qualquer byte. Internamente vira dois arrays: `bytes[]` (o
valor) e `mask[]` (1 = tem que bater, 0 = ignora).

## O algoritmo
Varredura ingênua: para cada posição possível no buffer, compara byte a byte
respeitando a máscara; a primeira posição onde tudo bate é o resultado. Simples e
suficiente para buffers de módulo; O(n·m).

## Verificação (função pura, sem jogo)
9 testes com buffer conhecido: padrão exato, curinga no meio, só-curingas, início,
fim, ausente (-1), padrão inválido (-2), padrão maior que o buffer. Todos passam.

E num arquivo real (`inlinehook.exe`), o padrão do prólogo `89 54 24 10 89 4C 24 08`
achou 7 ocorrências — coerente, pois várias funções têm o mesmo prólogo MSVC.

## Uso em RE de verdade
1. No disassembler, achar a instrução/função de interesse.
2. Copiar os bytes, trocar por `??` os que variam (deslocamentos, endereços).
3. Escanear o módulo em runtime (`ReadProcessMemory` + este motor) para resolver o
   endereço atual — base de configs de offset resistentes a atualização.
