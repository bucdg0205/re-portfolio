/* payload.dll — carga injetada. Ao ser carregada no processo alvo, escreve um log
   provando que rodou DENTRO dele (PID, caminho do modulo host e horario).
   Trabalho pesado nao vai no DllMain (loader lock): e feito numa thread separada. */
#include <windows.h>
#include <stdio.h>
#include <time.h>

static DWORD WINAPI worker(LPVOID param) {
    (void)param;
    char host[MAX_PATH] = {0};
    GetModuleFileNameA(NULL, host, MAX_PATH); /* executavel que nos hospeda */

    FILE* f = NULL;
    fopen_s(&f, "C:\\Users\\tmncs\\re-lab\\inject\\injected_log.txt", "a");
    if (f) {
        time_t t = time(NULL);
        char ts[64] = {0};
        ctime_s(ts, sizeof(ts), &t);
        fprintf(f, "DLL rodando DENTRO do PID %lu | host=%s | %s",
                GetCurrentProcessId(), host, ts);
        fclose(f);
    }
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        HANDLE th = CreateThread(NULL, 0, worker, NULL, 0, NULL);
        if (th) CloseHandle(th);
    }
    return TRUE;
}
