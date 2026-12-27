# Reverse Engineering — portfólio

Estudos e ferramentas de engenharia reversa em Windows x64 (MSVC, Ghidra, C/C++).
Foco em análise de binário, structs, pointer chains e leitura de memória de processo.

## Conteúdo

### `memreader/` — leitor de memória externo
Ferramenta em C++ que lê e escreve um valor na memória de outro processo seguindo
uma pointer chain (`base + RVA → +offset → +offset → valor`), acompanhada de um
programa-alvo de treino próprio. Demonstra `OpenProcess`, `ReadProcessMemory`,
descoberta de base de módulo com ASLR e validação nas fronteiras.
Ver `memreader/README.md`.

### `writeups/` — resolução de crackmes
Write-ups de três crackmes, cada um cobrindo uma técnica:
- `crackme01.md` — senha em texto claro (strings + xref).
- `crackme02.md` — senha ofuscada com XOR fixo (ler lógica e inverter).
- `crackme03.md` — XOR variável por posição (inverter transformação por índice).

### `crackmes/` — fontes analisados
Código-fonte dos crackmes usados nos write-ups, para referência.

## Ambiente
Windows 11 x64 · MSVC (VS 2022 Build Tools) · Ghidra 12.2 · C++20

## Nota
Material educacional. As ferramentas são usadas com alvos de treino próprios,
no próprio computador.
