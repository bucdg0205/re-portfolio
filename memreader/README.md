# memreader — leitor de memória externo (projeto educacional)

Ferramenta de linha de comando em C++ que lê (e opcionalmente escreve) um valor
na memória de outro processo seguindo uma **pointer chain**. Feita para estudo de
engenharia reversa, com um programa-alvo de treino próprio incluído — não depende
de, nem interage com, software de terceiros.

## O que demonstra
- `OpenProcess` + `ReadProcessMemory` / `WriteProcessMemory`.
- Descoberta da base de módulo de outro processo via `CreateToolhelp32Snapshot`
  (`MODULEENTRY32`), lidando com ASLR (a base muda a cada execução).
- Resolução de uma cadeia de ponteiros: `base + RVA → +offset → +offset → valor`.
- Validação nas fronteiras reais: rejeição de ponteiros nulos/implausíveis e
  tratamento de leitura/escrita parcial como falha.

## Arquivos
- `target.c` — alvo de treino. Mantém um `Jogador` na memória pela cadeia
  `g_jogo (global) → (+0x08) jogador → (+0x10) vida`, fica vivo e muda a vida a
  cada segundo. Imprime seus próprios endereços apenas para conferência.
- `reader.cpp` — o leitor/escritor externo (read, set, freeze).
- `target2.c` — segundo alvo, com uma função de dano explícita que decrementa a
  vida a cada ciclo, usado para demonstrar patch de instrução.
- `patcher.cpp` — localiza, por assinatura de bytes (AOB), a instrução `dec eax`
  da função de dano na memória do alvo e a substitui por `NOP NOP`, congelando a
  vida sem reescrever o valor. Usa `VirtualProtectEx` + `WriteProcessMemory` +
  `FlushInstructionCache`.
- `scanner.cpp` — localizador de valor estilo Cheat Engine: varre a memória
  (`VirtualQueryEx` + `ReadProcessMemory`) e refina por next-scan até convergir no
  endereço de um valor, sem conhecer offset. Modos: `scan`, `next`, `list`.

## Duas técnicas de "congelar" um valor
- **Escrita contínua (`reader.exe <pid> freeze <v>`):** reescreve o valor a cada
  ciclo. Simples; disputa com o loop do jogo a cada frame.
- **Patch de instrução (`patcher.exe <pid>`):** neutraliza a instrução que altera
  o valor. Mais estável; baseado em assinatura (AOB), então independe de endereço
  fixo e tende a sobreviver a mudanças de layout entre builds.

## Build (MSVC x64, Windows)
```
cl /nologo /Zi /Fetarget.exe  target.c
cl /nologo /Zi /Fetarget2.exe target2.c
cl /nologo /EHsc /W4 reader.cpp
cl /nologo /EHsc /W4 patcher.cpp
cl /nologo /EHsc /W4 scanner.cpp
```

## Uso
```
target.exe                  # inicie o alvo; anote o PID que ele imprime
reader.exe <pid>            # lê a vida ao vivo
reader.exe <pid> set 999    # escreve 999 na vida (uma vez)
reader.exe <pid> freeze 999 # reescreve 999 continuamente
reader.exe                  # sem PID: procura "target.exe" automaticamente

target2.exe                 # inicie o segundo alvo (vida cai sozinha)
patcher.exe <pid>           # patch da instrução de dano -> vida congela

scanner.exe <pid> scan 100  # acha candidatos com valor 100
scanner.exe <pid> next 99   # refina conforme o valor muda (ache o endereço)
```

## Config de offsets (importante)
Os offsets e o RVA ficam em `namespace cfg` no topo de `reader.cpp` e são
**específicos deste build** do `target.exe`. Recompilar o alvo muda o RVA do
global e exige re-medir (via Ghidra ou pelo próprio printout do alvo). Separar o
que é medido do que é assumido é regra do ofício.

## Observação sobre escrita
Escrever um valor que o alvo reescreve a cada ciclo é sobrescrito no ciclo
seguinte — comportamento esperado. "Congelar" um valor exige escrever
repetidamente, ou neutralizar a instrução que o atualiza; isso está fora do
escopo deste exemplo.

## Aviso
Projeto para fins educacionais, usado exclusivamente com o alvo de treino que o
acompanha, no próprio computador.
