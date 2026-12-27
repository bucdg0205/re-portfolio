/* injector.exe — injeta uma DLL em um processo pela tecnica classica:
   VirtualAllocEx (reserva memoria no alvo) -> WriteProcessMemory (grava o caminho
   da DLL) -> CreateRemoteThread apontando para LoadLibraryA (o alvo carrega a DLL).
   Funciona porque kernel32.dll esta no mesmo endereco em todos os processos da sessao,
   entao o endereco de LoadLibraryA e valido tambem no alvo.
   Uso: injector.exe <pid> <caminho_da_dll>
   Build: cl /nologo /W4 injector.c */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char** argv) {
    if (argc < 3) { printf("uso: injector.exe <pid> <caminho_da_dll>\n"); return 1; }
    DWORD pid = (DWORD)strtoul(argv[1], NULL, 10);

    char full[MAX_PATH] = {0};
    if (!GetFullPathNameA(argv[2], MAX_PATH, full, NULL)) { printf("caminho invalido\n"); return 1; }
    if (GetFileAttributesA(full) == INVALID_FILE_ATTRIBUTES) { printf("DLL nao encontrada: %s\n", full); return 1; }
    printf("Injetando '%s' no PID %lu\n", full, pid);

    HANDLE proc = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                              PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
                              FALSE, pid);
    if (!proc) { printf("OpenProcess falhou (%lu)\n", GetLastError()); return 1; }

    SIZE_T size = strlen(full) + 1;
    LPVOID remote = VirtualAllocEx(proc, NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) { printf("VirtualAllocEx falhou (%lu)\n", GetLastError()); CloseHandle(proc); return 1; }

    SIZE_T written = 0;
    if (!WriteProcessMemory(proc, remote, full, size, &written) || written != size) {
        printf("WriteProcessMemory falhou (%lu)\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE); CloseHandle(proc); return 1;
    }

    FARPROC loadLib = GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA");
    if (!loadLib) {
        printf("GetProcAddress(LoadLibraryA) falhou (%lu)\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE); CloseHandle(proc); return 1;
    }

    HANDLE th = CreateRemoteThread(proc, NULL, 0, (LPTHREAD_START_ROUTINE)loadLib, remote, 0, NULL);
    if (!th) {
        printf("CreateRemoteThread falhou (%lu)\n", GetLastError());
        VirtualFreeEx(proc, remote, 0, MEM_RELEASE); CloseHandle(proc); return 1;
    }

    WaitForSingleObject(th, 5000);
    DWORD code = 0; GetExitCodeThread(th, &code); // low 32 bits do HMODULE retornado
    printf("CreateRemoteThread ok. LoadLibraryA retornou (32 bits baixos) = 0x%lx\n", code);
    if (code == 0) printf("AVISO: retorno 0 -> a DLL pode nao ter carregado.\n");
    else           printf("Sucesso provavel: HMODULE nao-nulo. Confira o log da DLL.\n");

    CloseHandle(th);
    VirtualFreeEx(proc, remote, 0, MEM_RELEASE);
    CloseHandle(proc);
    return 0;
}
