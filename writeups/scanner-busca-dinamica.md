# Busca dinâmica de valor na memória (scan / next scan)

Como encontrar o endereço de um valor (ex.: vida) **sem** conhecer offset nem
pointer chain, usando varredura e refinamento — o fluxo clássico do Cheat Engine.
Alvo de treino próprio.

## Ideia
Um valor desconhecido na memória pode ser localizado por eliminação:

1. **First scan:** varre toda a memória commitada e legível do processo e guarda
   todos os endereços cujo conteúdo (int 32 bits) é igual ao valor atual.
2. **Next scan:** depois que o valor muda no programa, relê só os candidatos
   guardados e mantém apenas os que agora batem com o novo valor.
3. Repetindo, os candidatos convergem para o endereço real.

Coincidências (muitos endereços com o mesmo número) são eliminadas porque é
improvável que outro endereço siga exatamente a mesma sequência de mudanças.

## Implementação
- Enumeração de memória: `VirtualQueryEx` percorrendo o espaço de endereços;
  consideradas só regiões `MEM_COMMIT` legíveis (sem `PAGE_GUARD`/`PAGE_NOACCESS`).
- Leitura: `ReadProcessMemory` por região; comparação de 4 em 4 bytes.
- Estado entre execuções: lista de candidatos salva em `scan_state.txt`.

Uso:
```
scanner.exe <pid> scan <valor>   # primeira varredura
scanner.exe <pid> next <valor>   # refina
scanner.exe <pid> list           # mostra candidatos
```

## Resultado observado
Alvo com a vida mudando a cada segundo:
```
scan de 98: 157 candidatos
next 96   : 157 -> 1   (0x...D5C0)
next 94/92/90 : 1      (estável)
```
O endereço final (`0x000001B816E3D5C0`) coincidiu exatamente com o endereço real
da variável, impresso pelo próprio alvo para conferência.

## Estática vs dinâmica
- **Estática (Ghidra):** lê o código, recupera offsets e pointer chain. Robusta e
  reaproveitável entre sessões (a cadeia parte de um endereço fixo do módulo).
- **Dinâmica (scanner):** não exige RE prévio; acha o endereço atual pelo valor.
  O endereço muda a cada execução (heap/ASLR), então costuma ser o ponto de
  partida para depois descobrir a pointer chain estável.

As duas se complementam: scanner acha o endereço agora; a análise estática
transforma isso numa cadeia reutilizável.
