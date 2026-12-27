/* hookdll.dll — instala um IAT hook na funcao Sleep do modulo principal do alvo.
   Troca, na Import Address Table, o ponteiro de Sleep pelo nosso hookedSleep.
   O nosso hook registra a chamada e repassa para a Sleep original. */
#include <windows.h>
#include <stdio.h>
#include <string.h>

typedef void (WINAPI *Sleep_t)(DWORD);
static Sleep_t realSleep = NULL;

static void logline(const char* msg) {
    FILE* f = NULL;
    fopen_s(&f, "C:\\Users\\tmncs\\re-lab\\hook\\hook_log.txt", "a");
    if (f) { fprintf(f, "%s\n", msg); fclose(f); }
}

/* nosso substituto de Sleep */
static void WINAPI hookedSleep(DWORD ms) {
    char b[160];
    sprintf_s(b, sizeof(b), "hookedSleep: Sleep(%lu) interceptada no PID %lu", ms, GetCurrentProcessId());
    logline(b);
    if (realSleep) realSleep(ms); else Sleep(ms); /* chama a original, sem recursao */
}

/* troca o ponteiro de 'targetFunc' no IAT do modulo principal por 'newFunc' */
static int installIATHook(const char* targetFunc, void* newFunc, void** origOut) {
    BYTE* base = (BYTE*)GetModuleHandleA(NULL);
    IMAGE_DOS_HEADER* dos = (IMAGE_DOS_HEADER*)base;
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + dos->e_lfanew);
    IMAGE_DATA_DIRECTORY dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return 0;

    IMAGE_IMPORT_DESCRIPTOR* desc = (IMAGE_IMPORT_DESCRIPTOR*)(base + dir.VirtualAddress);
    for (; desc->Name; desc++) {
        DWORD intRva = desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk;
        IMAGE_THUNK_DATA* nameThunk = (IMAGE_THUNK_DATA*)(base + intRva);
        IMAGE_THUNK_DATA* iatThunk  = (IMAGE_THUNK_DATA*)(base + desc->FirstThunk);
        for (; nameThunk->u1.AddressOfData; nameThunk++, iatThunk++) {
            if (nameThunk->u1.Ordinal & IMAGE_ORDINAL_FLAG) continue; /* por ordinal: pula */
            IMAGE_IMPORT_BY_NAME* ibn = (IMAGE_IMPORT_BY_NAME*)(base + nameThunk->u1.AddressOfData);
            if (strcmp((const char*)ibn->Name, targetFunc) == 0) {
                DWORD oldProt;
                VirtualProtect(&iatThunk->u1.Function, sizeof(void*), PAGE_READWRITE, &oldProt);
                if (origOut) *origOut = (void*)(ULONG_PTR)iatThunk->u1.Function;
                iatThunk->u1.Function = (ULONGLONG)(ULONG_PTR)newFunc;
                VirtualProtect(&iatThunk->u1.Function, sizeof(void*), oldProt, &oldProt);
                return 1;
            }
        }
    }
    return 0;
}

static DWORD WINAPI worker(LPVOID p) {
    (void)p;
    int ok = installIATHook("Sleep", (void*)hookedSleep, (void**)&realSleep);
    logline(ok ? "IAT hook em Sleep: INSTALADO" : "IAT hook: Sleep nao encontrada no IAT");
    return 0;
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        HANDLE t = CreateThread(NULL, 0, worker, NULL, 0, NULL);
        if (t) CloseHandle(t);
    }
    return TRUE;
}
