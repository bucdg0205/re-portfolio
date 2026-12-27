# inject — injeção de DLL (CreateRemoteThread + LoadLibrary)

Demonstra a técnica clássica de injeção de DLL no Windows x64: fazer um processo
alvo carregar uma DLL nossa, de modo que o código passe a rodar **dentro** dele
(interno), com acesso direto à sua memória — ao contrário de uma ferramenta
externa, que depende de `ReadProcessMemory`/`WriteProcessMemory`.

Alvo de treino próprio incluído.

## Peças
- `target3.c` → `target3.exe` — alvo: só fica vivo imprimindo o PID.
- `payload.c` → `payload.dll` — a carga. No `DllMain` (attach) dispara uma thread
  que escreve um log provando que rodou dentro do alvo (PID + módulo host). Trabalho
  pesado fica fora do `DllMain` para evitar loader lock.
- `injector.c` → `injector.exe` — o injetor.

## Como a injeção funciona
1. `OpenProcess` no alvo (com direitos de criar thread e escrever memória).
2. `VirtualAllocEx` — reserva memória no alvo para guardar o caminho da DLL.
3. `WriteProcessMemory` — grava o caminho nessa memória.
4. `GetProcAddress(LoadLibraryA)` — endereço de `LoadLibraryA` em `kernel32.dll`;
   é válido no alvo porque `kernel32` fica no mesmo endereço em todos os processos
   da sessão.
5. `CreateRemoteThread` apontando para `LoadLibraryA`, com o caminho como argumento
   → o alvo carrega a DLL e o `DllMain` executa.

## Build (MSVC x64)
```
cl /nologo target3.c
cl /nologo /LD payload.c
cl /nologo /W4 injector.c
```

## Uso
```
target3.exe                         # inicie o alvo; anote o PID
injector.exe <pid> payload.dll      # injeta a DLL
```
Prova: `injected_log.txt` é criado com o PID do alvo, e `payload.dll` aparece na
lista de módulos do processo alvo.

## Externo vs interno
- **Externo** (ver `../memreader`): lê/escreve de fora; mais simples, sem injetar.
- **Interno** (aqui): o código vive no processo; acessa ponteiros e chama funções
  do alvo diretamente, sem APIs de memória entre processos. É a base de overlays,
  hooks e a maioria do tooling avançado.

## Aviso
Material educacional, usado com o alvo de treino próprio, no próprio computador.
