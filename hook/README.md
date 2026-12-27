# hook — IAT hook (interceptação de função)

Demonstra **IAT hooking**: trocar, na Import Address Table de um módulo, o ponteiro
de uma função importada pelo endereço de uma função nossa. Toda chamada àquela
função passa a executar o nosso código, que decide o que fazer e se chama a original.

Combina com a injeção de DLL: a DLL é injetada no alvo (ver `../inject`) e, de
dentro, instala o hook. Alvo de treino próprio.

## Peças
- `target4.c` → `target4.exe` — alvo: chama `Sleep` (importada de kernel32) num laço.
- `hookdll.c` → `hookdll.dll` — DLL que, ao ser carregada, acha `Sleep` no IAT do
  módulo principal e redireciona para `hookedSleep`, que loga e repassa à original.

## Como o IAT hook funciona
1. `GetModuleHandleA(NULL)` → base do módulo principal.
2. Percorre os cabeçalhos PE até `IMAGE_DIRECTORY_ENTRY_IMPORT`.
3. Para cada DLL importada, percorre os thunks: a INT (nomes) e a IAT (ponteiros).
4. Acha o thunk cujo nome é `Sleep`.
5. `VirtualProtect` no slot da IAT → salva o ponteiro original → escreve o endereço
   do nosso hook → restaura a proteção.

Depois disso, `call [IAT_Sleep]` no alvo chama `hookedSleep`. O hook chama o
ponteiro original salvo (não o slot), evitando recursão.

## Build (MSVC x64)
```
cl /nologo target4.c
cl /nologo /LD hookdll.c
```

## Uso
```
target4.exe                                  # inicie o alvo; anote o PID
..\inject\injector.exe <pid> hookdll.dll     # injeta a DLL (ela instala o hook)
```
Prova: `hook_log.txt` recebe "IAT hook ... INSTALADO" e uma linha
"Sleep(1000) interceptada" a cada iteração do laço do alvo.

## Tipos de hook (contexto)
- **IAT hook** (aqui): troca ponteiro na tabela de imports. Limpo, sem patch de código.
- **VMT hook**: troca ponteiro na vtable de um objeto C++ (usado em render D3D/OpenGL).
- **Inline/trampoline hook**: sobrescreve o início da função com um `jmp`; mais
  poderoso (pega qualquer função, não só importadas) e mais delicado (realocar bytes).

## Aviso
Material educacional, usado com o alvo de treino próprio, no próprio computador.
