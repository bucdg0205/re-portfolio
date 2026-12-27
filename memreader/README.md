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
- `reader.cpp` — o leitor/escritor externo.

## Build (MSVC x64, Windows)
```
cl /nologo /Zi /Fetarget.exe target.c
cl /nologo /EHsc /W4 reader.cpp
```

## Uso
```
target.exe                 # inicie o alvo; anote o PID que ele imprime
reader.exe <pid>           # lê a vida ao vivo
reader.exe <pid> set 999   # escreve 999 na vida (demonstração)
reader.exe                 # sem PID: procura "target.exe" automaticamente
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
