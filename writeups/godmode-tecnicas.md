# Duas formas de congelar um valor: escrita contínua vs patch de instrução

Estudo prático de como manter um valor (ex.: vida) fixo na memória de um processo,
usando um alvo de treino próprio. São duas abordagens com trade-offs distintos.

## 1. Escrita contínua (freeze)
Reescrever o valor desejado repetidamente, mais rápido que o loop do programa.

- Resolve a pointer chain `base + RVA → +0x08 → +0x10` a cada ciclo e grava o valor.
- Prós: simples; não altera código.
- Contras: disputa com o programa a cada frame; se o programa escreve mais rápido,
  o valor "pisca".

Implementação: `reader.exe <pid> freeze <valor>` (laço com `WriteProcessMemory`).

## 2. Patch de instrução (NOP)
Neutralizar a instrução que altera o valor, em vez de corrigir o valor depois.

Na função de dano, a sequência relevante é:
```
mov eax,[rax+10h]   ; carrega vida      (8B 40 10)
dec eax             ; vida - 1          (FF C8)   <- alvo
mov [rcx+10h],eax   ; grava vida        (89 41 10)
```
Trocar `dec eax` (`FF C8`) por `NOP NOP` (`90 90`) faz a função carregar e gravar
o mesmo valor: a vida para de cair, sem ninguém reescrevê-la.

Localização por **assinatura de bytes (AOB)**:
`8B 40 10 FF C8 48 8B 4C 24 08 89 41 10`, com o `dec` no offset 3. Escanear a
imagem do módulo na memória encontra a instrução no endereço real de execução,
independentemente de ASLR.

Mecânica da escrita em código: `VirtualProtectEx` (tornar gravável) →
`WriteProcessMemory` → restaurar proteção → `FlushInstructionCache`.

- Prós: estável; baseado em padrão de código, tende a sobreviver a mudanças de
  layout entre builds (enquanto a instrução mantiver a forma).
- Contras: exige achar e entender a instrução certa; alterar código é mais
  invasivo que alterar um dado.

Implementação: `patcher.exe <pid>`.

## Resultado observado
Alvo com vida caindo de 1000: após o patch, a vida travou (ex.: 989) e permaneceu
constante nas leituras seguintes. A técnica de freeze produz o mesmo efeito visível
por caminho diferente.

## Conclusão
Alterar dado (freeze) é rápido de implementar; alterar código (patch) é mais
robusto e é a base de boa parte do tooling sério. Saber os dois, e quando usar
cada um, é fundamento de engenharia reversa aplicada.
