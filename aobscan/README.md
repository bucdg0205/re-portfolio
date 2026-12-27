# aobscan — pattern scan (AOB) com wildcards

Motor reutilizável de busca por assinatura de bytes (Array Of Bytes) com curingas.
Generaliza a assinatura hardcoded do projeto `memreader` numa ferramenta de uso geral.

## Padrão
Bytes em hex separados por espaço; `?` ou `??` é curinga:
```
48 8B ?? 10 FF C8
```

## Arquivos
- `aobscan.h` — motor (funções puras): `aob_parse`, `aob_scan`, `aob_find`.
- `test_aob.c` — 9 testes unitários com buffer conhecido.
- `aobscan.c` — CLI: procura um padrão num arquivo e lista todas as ocorrências.

## Build e teste
```
cl /nologo /W4 test_aob.c    &&  test_aob.exe      # TODOS OS TESTES PASSARAM
cl /nologo aobscan.c
aobscan.exe caminho\arquivo.exe "48 8B ?? 10 FF C8"
```

## Cobertura dos testes
Padrão exato, curinga `??` e `?`, no início/meio/fim, só-curingas, ausente (-1),
padrão inválido (-2), padrão maior que o buffer (-1).

## Verificação em arquivo real
Rodado contra `inlinehook.exe` procurando o prólogo `89 54 24 10 89 4C 24 08`:
achou 7 ocorrências (funções que compartilham o prólogo MSVC de 2 argumentos).

## API
```c
long aob_find(const uint8_t* data, size_t size, const char* pattern);
// retorna offset da 1a ocorrencia, -1 (nao achou) ou -2 (padrao invalido)
```

Funções puras (sem estado/IO) para serem testadas sem alvo. Para escanear memória de
processo, basta alimentar `aob_scan` com buffers lidos via `ReadProcessMemory`
(ver `memreader`).
