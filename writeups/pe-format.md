# Lendo o formato PE na mão

Como um `.exe`/`.dll` do Windows se organiza, e como percorrê-lo para extrair seções,
imports e exports — a base para entender qualquer binário antes do disassembler.

## A cadeia de cabeçalhos
```
IMAGE_DOS_HEADER  (começa com 'MZ'; e_lfanew aponta para o próximo)
   -> IMAGE_NT_HEADERS (assinatura 'PE\0\0')
        -> FileHeader     (machine, nº de seções, timestamp)
        -> OptionalHeader (entry point, image base, subsystem, DataDirectory[])
-> tabela de IMAGE_SECTION_HEADER (uma por seção)
```

## RVA não é offset de arquivo
O detalhe que derruba quem está começando: endereços dentro do PE são **RVA**
(relativos à base quando carregado), mas num arquivo em disco os dados estão em
offsets de arquivo diferentes. A tradução usa a tabela de seções:
```
achar a seção S tal que  S.VirtualAddress <= rva < S.VirtualAddress + S.SizeOfRawData
offset = S.PointerToRawData + (rva - S.VirtualAddress)
```
Sem isso, seguir qualquer ponteiro do PE lê lixo.

## Imports
`DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT]` → array de `IMAGE_IMPORT_DESCRIPTOR`,
um por DLL. Cada um tem o nome da DLL e dois arrays paralelos de thunks: a INT
(nomes das funções) e a IAT (ponteiros resolvidos em runtime). Os nomes vêm de
`IMAGE_IMPORT_BY_NAME` (pulando 2 bytes de Hint). É a mesma estrutura que o IAT hook
manipula.

## Exports
`DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT]` → `IMAGE_EXPORT_DIRECTORY`.
`AddressOfNames` é um array de RVAs para strings, **ordenado alfabeticamente** (para
permitir busca binária por nome). Por isso a saída sai em ordem alfabética.

## Verificação
Comparado com `dumpbin`: imports e contagem/ordem dos exports batem (kernel32: 1698
exports, começando em `AcquireSRWLockExclusive`). Quando a sua leitura bate com a
ferramenta de referência, você sabe que entendeu a estrutura — não chutou.

## Para onde isso leva
Entender o PE é pré-requisito para: injeção (onde carregar), hooks de IAT (achar o
slot), manual mapping (carregar uma DLL sem o loader), e parsing de assinaturas por
seção.
