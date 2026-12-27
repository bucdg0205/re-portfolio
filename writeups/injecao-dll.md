# Injeção de DLL — do externo ao interno

Como fazer código próprio rodar **dentro** de outro processo, usando a técnica
clássica `CreateRemoteThread` + `LoadLibraryA`. Alvo de treino próprio.

## Por que injetar
Uma ferramenta externa lê e escreve a memória de outro processo com
`ReadProcessMemory`/`WriteProcessMemory` — funciona, mas é "de fora". Injetando uma
DLL, o código passa a executar no espaço de endereços do alvo: ele acessa ponteiros
e chama funções do alvo **diretamente**, sem APIs entre processos. É a base de
overlays, hooks e da maior parte do tooling avançado.

## A técnica, passo a passo
1. `OpenProcess` com direitos de criar thread e escrever memória no alvo.
2. `VirtualAllocEx` reserva um buffer no alvo para o caminho da DLL.
3. `WriteProcessMemory` grava o caminho (string) nesse buffer.
4. `GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA")` — o endereço
   de `LoadLibraryA`. Detalhe-chave: `kernel32.dll` é mapeada no **mesmo endereço**
   em todos os processos de uma sessão, então esse ponteiro vale no alvo.
5. `CreateRemoteThread(alvo, ..., LoadLibraryA, buffer, ...)` — cria uma thread no
   alvo que executa `LoadLibraryA(caminho)`. O alvo carrega a DLL e o `DllMain` roda.

## Cuidados
- Trabalho pesado não vai no `DllMain` (risco de *loader lock*): o `DllMain` só
  dispara uma thread (`CreateThread`) que faz o resto.
- O retorno de `CreateRemoteThread` via `GetExitCodeThread` são os 32 bits baixos
  do `HMODULE` — bom como sinal de sucesso, não como handle real.

## Resultado observado
Injetando no alvo (PID 15552):
```
LoadLibraryA retornou (32 bits baixos) = 0x52e00000
log: "DLL rodando DENTRO do PID 15552 | host=...\target3.exe"
payload.dll carregada em 0x7FFB52E00000 (low 32 = 52E00000, confere)
```
A DLL escreveu o log de dentro do alvo e apareceu na lista de módulos do processo —
injeção confirmada.

## Próximos passos nessa linha
Com código rodando dentro, os passos seguintes naturais são: acessar a struct do
jogo por ponteiro direto (sem RPM), e instalar *hooks* (VMT/inline) para interceptar
funções — ex.: render (ESP/overlay) ou lógica (dano, munição).
