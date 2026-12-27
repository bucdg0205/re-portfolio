// patcher — demonstra "god mode" por PATCH de instrucao (signature scan + NOP).
// Acha, na memoria do processo alvo, a instrucao 'dec eax' da funcao de dano por
// uma assinatura de bytes (AOB) e a substitui por NOPs, congelando a vida sem
// reescrever o valor. Alvo de treino proprio (target2.exe).
//
// Uso: patcher.exe [pid]      (sem pid, procura target2.exe)
// Build: cl /nologo /EHsc /W4 patcher.cpp
#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>

struct Handle {
    HANDLE h{ nullptr };
    explicit Handle(HANDLE x = nullptr) : h(x) {}
    ~Handle() { if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    explicit operator bool() const { return h && h != INVALID_HANDLE_VALUE; }
};

static DWORD findPid(const char* name) {
    Handle snap{ CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0) };
    if (!snap) return 0;
    PROCESSENTRY32 pe{}; pe.dwSize = sizeof(pe);
    if (Process32First(snap.h, &pe))
        do { if (_stricmp(pe.szExeFile, name) == 0) return pe.th32ProcessID; }
        while (Process32Next(snap.h, &pe));
    return 0;
}

static bool getModule(DWORD pid, const char* name, uintptr_t& base, SIZE_T& size) {
    Handle snap{ CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid) };
    if (!snap) return false;
    MODULEENTRY32 me{}; me.dwSize = sizeof(me);
    if (Module32First(snap.h, &me))
        do {
            if (_stricmp(me.szModule, name) == 0) {
                base = reinterpret_cast<uintptr_t>(me.modBaseAddr);
                size = me.modBaseSize;
                return true;
            }
        } while (Module32Next(snap.h, &me));
    return false;
}

// assinatura da sequencia: mov eax,[rax+10]; dec eax; mov rcx,[rsp+8]; mov [rcx+10],eax
static const unsigned char SIG[] = {
    0x8B,0x40,0x10, 0xFF,0xC8, 0x48,0x8B,0x4C,0x24,0x08, 0x89,0x41,0x10
};
static const size_t DEC_OFFSET = 3; // posicao do 'FF C8' dentro da assinatura

int main(int argc, char** argv) {
    const char* NAME = "target2.exe";
    DWORD pid = (argc >= 2) ? static_cast<DWORD>(strtoul(argv[1], nullptr, 10)) : 0;
    if (pid == 0) pid = findPid(NAME);
    if (pid == 0) { printf("%s nao esta rodando.\n", NAME); return 1; }

    Handle proc{ OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ |
                             PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, pid) };
    if (!proc) { printf("OpenProcess falhou (%lu).\n", GetLastError()); return 1; }

    uintptr_t base = 0; SIZE_T size = 0;
    if (!getModule(pid, NAME, base, size)) { printf("modulo nao encontrado.\n"); return 1; }
    printf("PID=%lu base=0x%p size=0x%zx\n", pid, reinterpret_cast<void*>(base), size);

    // le a imagem do modulo
    std::vector<unsigned char> buf(size);
    SIZE_T got = 0;
    if (!ReadProcessMemory(proc.h, reinterpret_cast<LPCVOID>(base), buf.data(), size, &got) || got == 0) {
        printf("ReadProcessMemory falhou (%lu).\n", GetLastError());
        return 1;
    }

    // scan da assinatura
    size_t hit = SIZE_MAX;
    for (size_t i = 0; i + sizeof(SIG) <= got; i++) {
        if (memcmp(buf.data() + i, SIG, sizeof(SIG)) == 0) { hit = i; break; }
    }
    if (hit == SIZE_MAX) { printf("assinatura nao encontrada.\n"); return 1; }

    uintptr_t decAddr = base + hit + DEC_OFFSET;
    printf("assinatura em 0x%p; 'dec eax' em 0x%p\n",
           reinterpret_cast<void*>(base + hit), reinterpret_cast<void*>(decAddr));

    // torna gravavel, escreve 90 90, restaura protecao
    DWORD oldProt = 0;
    if (!VirtualProtectEx(proc.h, reinterpret_cast<LPVOID>(decAddr), 2, PAGE_EXECUTE_READWRITE, &oldProt)) {
        printf("VirtualProtectEx falhou (%lu).\n", GetLastError());
        return 1;
    }
    unsigned char nops[2] = { 0x90, 0x90 };
    SIZE_T put = 0;
    bool ok = WriteProcessMemory(proc.h, reinterpret_cast<LPVOID>(decAddr), nops, 2, &put) && put == 2;
    DWORD tmp = 0;
    VirtualProtectEx(proc.h, reinterpret_cast<LPVOID>(decAddr), 2, oldProt, &tmp);
    FlushInstructionCache(proc.h, reinterpret_cast<LPCVOID>(decAddr), 2);

    if (!ok) { printf("WriteProcessMemory falhou (%lu).\n", GetLastError()); return 1; }
    printf("PATCH aplicado: 'dec eax' -> NOP NOP. A vida deve parar de cair.\n");
    return 0;
}
