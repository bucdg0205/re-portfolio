# peinfo — inspetor de arquivo PE (x64)

Lê um arquivo PE (`.exe`/`.dll`) e imprime cabeçalhos, seções, imports (DLL +
funções) e exports. Útil em RE para entender um binário antes de abrir no
disassembler.

## Ponto técnico central: RVA → offset
Num arquivo em disco (não carregado), um RVA (Relative Virtual Address) **não é** o
offset no arquivo. A tradução usa a tabela de seções: achar a seção que contém o RVA
e calcular `PointerToRawData + (rva - VirtualAddress)`. Está em `rva_to_off()`.

## O que imprime
- **Cabeçalho**: machine, PE32/PE32+, nº de seções, timestamp, entry point, image
  base, size of image, subsystem.
- **Seções**: nome, RVA, tamanho virtual/raw, flags C/R/W/X.
- **Imports**: por DLL, as funções (por nome ou por ordinal).
- **Exports**: nomes exportados.

## Build e uso
```
cl /nologo peinfo.c
peinfo.exe caminho\arquivo.exe
```

## Verificação contra dumpbin (ground truth)
- `inlinehook.exe`: 6 seções com flags corretas (`.text` = CR-X, `.data` = RW),
  94 imports do KERNEL32 — inclui as APIs usadas (`VirtualAlloc`, `VirtualProtect`,
  `FlushInstructionCache`).
- `kernel32.dll`: 1698 exports; os primeiros nomes batem com `dumpbin /exports`
  na mesma ordem alfabética (`AcquireSRWLockExclusive`, `AcquireSRWLockShared`,
  `ActivateActCtx`, ...) — a tabela de nomes do PE é ordenada para busca binária.

## Nota
Implementado para PE32+ (x64). PE32 (32-bit) é detectado e sinalizado, mas o
percurso de imports assume thunks de 64 bits.
