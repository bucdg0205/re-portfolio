# Reverse Engineering — portfólio

Estudos e ferramentas de **engenharia reversa em Windows x64**, em C/C++, usando
MSVC e Ghidra. Foco em análise de binário, structs, pointer chains, leitura e
manipulação de memória de processo.

> Material educacional. Todas as ferramentas são usadas com **alvos de treino
> próprios**, que acompanham o repositório, no próprio computador.

## Técnicas demonstradas

| Área | O que o código mostra |
|------|-----------------------|
| Leitura de memória | Resolução de pointer chain (`base + RVA → +offset → valor`) com `ReadProcessMemory` |
| Escrita de memória | `WriteProcessMemory`, "freeze" por reescrita contínua |
| Patch de instrução | Localização por assinatura de bytes (AOB) + `NOP` via `VirtualProtectEx` |
| Scanning | Busca de valor estilo Cheat Engine (first scan / next scan) com `VirtualQueryEx` |
| Análise estática | Leitura de assembly e decompilação (Ghidra); recuperação de offsets e lógica |
| Deofuscação | Inversão de esquemas de validação (XOR fixo e por índice) em crackmes |
| Injeção de DLL | `CreateRemoteThread` + `LoadLibraryA`: código próprio rodando dentro do alvo |
| Hooking (IAT) | Interceptar função importada trocando ponteiro na tabela de imports |
| Hooking (inline) | Trampoline hook: desviar qualquer função e manter a original chamável |
| Matemática de ESP | world-to-screen (view-projection → pixel), função pura testada |
| Pattern scan (AOB) | busca por assinatura de bytes com wildcards, motor + testes |
| Formato PE | inspetor de PE (seções, imports, exports), RVA→offset, vs dumpbin |
| Hooking (VMT) | trocar ponteiro na vtable; hook de `Present` D3D11 comprovado |
| ESP (D3D11) | hook de Present + geometria do box (w2s); desenho não verificado no jogo |
| Render ESP (D3D11) | desenhar o box em D3D11 e comprovar nos pixels (readback + imagem) |

## Estrutura

### `memreader/` — toolkit de memória
- `reader.cpp` — ler / escrever / freeze de um valor via pointer chain.
- `patcher.cpp` — patch de instrução por assinatura (AOB → NOP).
- `scanner.cpp` — localizador de valor (scan / next scan).
- `target.c`, `target2.c` — alvos de treino próprios.
- Detalhes e uso em [`memreader/README.md`](memreader/README.md).

### `inject/` — injeção de DLL
- `injector.c` — injetor clássico (`VirtualAllocEx` + `WriteProcessMemory` +
  `CreateRemoteThread` → `LoadLibraryA`).
- `payload.c` — DLL de carga que prova execução dentro do alvo.
- `target3.c` — alvo de treino. Detalhes em [`inject/README.md`](inject/README.md).

### `hook/` — interceptação de função (IAT hook)
- `hookdll.c` — DLL que, injetada no alvo, troca o ponteiro de `Sleep` no IAT por
  um hook próprio que loga e repassa à original.
- `target4.c` — alvo de treino. Detalhes em [`hook/README.md`](hook/README.md).

### `inlinehook/` — inline/trampoline hook
- `inlinehook.c` — patch `jmp` no início da função + trampolim (bytes roubados +
  jmp absoluto de volta) para manter a original chamável. Alvo próprio, testado.

### `vmthook/` — VMT hook (vtable)
- `vmthook.cpp` — troca entrada da vtable de um objeto próprio; comprova desvio e
  restauração. Técnica usada para hookar `Present`. Detalhes em [`vmthook/README.md`](vmthook/README.md).

### `esp/` — hook de Present (D3D11) + geometria de ESP
- `present_hook.cpp` — VMT hook em `IDXGISwapChain::Present` (índice 8), comprovado em
  device D3D11 real. `esp_box.h`/`test_esp_box.c` — geometria do box (reusa `w2s`), testada.
  Desenho na tela não verificado. Detalhes em [`esp/README.md`](esp/README.md).

### `esp_render/` — desenhar o box em D3D11 (com prova visual)
- `esp_render.cpp` — renderiza o box offscreen, lê os pixels de volta e salva a imagem
  (`esp_frame.png`). 239 pixels de contorno, 4 bordas conferidas. Detalhes em
  [`esp_render/README.md`](esp_render/README.md).

### `aobscan/` — pattern scan (AOB) com wildcards
- `aobscan.h` — motor puro (`aob_parse`/`aob_scan`/`aob_find`), `test_aob.c` (9 testes),
  `aobscan.c` — CLI para escanear arquivo. Detalhes em [`aobscan/README.md`](aobscan/README.md).

### `peinfo/` — inspetor de arquivo PE
- `peinfo.c` — cabeçalhos, seções, imports e exports; tradução RVA→offset; verificado
  contra `dumpbin`. Detalhes em [`peinfo/README.md`](peinfo/README.md).

### `w2s/` — world-to-screen (núcleo do ESP)
- `w2s.h` — função pura `WorldToScreen` (view-projection → pixel), convenção declarada.
- `test_w2s.c` — teste isolado com saídas calculadas à mão (6 casos, todos passam).
  Detalhes em [`w2s/README.md`](w2s/README.md).

### `writeups/` — análises
- `crackme01..03.md` — três crackmes, três técnicas (strings, XOR fixo, XOR por índice).
- `godmode-tecnicas.md` — freeze (dado) vs patch (código).
- `scanner-busca-dinamica.md` — busca de valor sem conhecer offset.

### `crackmes/` — fontes analisados

## Ambiente
Windows 11 x64 · MSVC (VS 2022 Build Tools) · Ghidra 12.2 · C++20

## Build
Em um Developer Prompt (ou após `vcvars64.bat`):
```
cd memreader
cl /nologo /Zi /Fetarget.exe  target.c
cl /nologo /Zi /Fetarget2.exe target2.c
cl /nologo /EHsc /W4 reader.cpp
cl /nologo /EHsc /W4 patcher.cpp
cl /nologo /EHsc /W4 scanner.cpp
```

## Licença
MIT — ver [LICENSE](LICENSE).
