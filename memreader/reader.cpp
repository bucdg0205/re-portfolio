// Leitor de memoria externo: le (e opcionalmente escreve) a vida de um processo alvo
// seguindo a pointer chain  base_do_modulo + RVA(g_jogo) -> (+0x08) -> (+0x10) vida.
//
// Uso:
//   reader.exe            -> procura o processo "target.exe"
//   reader.exe <pid>      -> usa o PID informado
//   reader.exe <pid> set <valor>  -> escreve <valor> na vida (demo de "god mode")
//
// Build: cl /nologo /EHsc /W4 reader.cpp
#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>

// ---- Config de offsets (MEDIDO do build atual do target.exe) ----
// Atencao: estes valores sao especificos deste build. Se target.c for recompilado,
// o RVA de g_jogo muda e precisa ser re-medido (Ghidra ou o printout do alvo).
namespace cfg {
    constexpr const char* TARGET_NAME = "target.exe";
    constexpr uintptr_t   RVA_G_JOGO  = 0x9d340; // &g_jogo = moduleBase + este RVA
    constexpr uintptr_t   OFF_JOGADOR = 0x08;    // Jogo   -> jogador
    constexpr uintptr_t   OFF_VIDA    = 0x10;    // Jogador-> vida
}

// RAII para HANDLE
struct Handle {
    HANDLE h{ nullptr };
    Handle() = default;
    explicit Handle(HANDLE x) : h(x) {}
    ~Handle() { if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    explicit operator bool() const { return h && h != INVALID_HANDLE_VALUE; }
};

static DWORD findPidByName(const char* name) {
    Handle snap{ CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0) };
    if (!snap) return 0;
    PROCESSENTRY32 pe{}; pe.dwSize = sizeof(pe);
    if (Process32First(snap.h, &pe)) {
        do {
            if (_stricmp(pe.szExeFile, name) == 0) return pe.th32ProcessID;
        } while (Process32Next(snap.h, &pe));
    }
    return 0;
}

// base do modulo principal (ou do modulo chamado 'name') dentro do processo pid
static uintptr_t getModuleBase(DWORD pid, const char* name) {
    Handle snap{ CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid) };
    if (!snap) return 0;
    MODULEENTRY32 me{}; me.dwSize = sizeof(me);
    if (Module32First(snap.h, &me)) {
        do {
            if (_stricmp(me.szModule, name) == 0)
                return reinterpret_cast<uintptr_t>(me.modBaseAddr);
        } while (Module32Next(snap.h, &me));
    }
    return 0;
}

// leitura validada: trata leitura parcial como falha
template <typename T>
static bool readMem(HANDLE proc, uintptr_t addr, T& out) {
    if (addr < 0x10000) return false; // rejeita ponteiro nulo/implausivel
    SIZE_T got = 0;
    if (!ReadProcessMemory(proc, reinterpret_cast<LPCVOID>(addr), &out, sizeof(T), &got))
        return false;
    return got == sizeof(T);
}

template <typename T>
static bool writeMem(HANDLE proc, uintptr_t addr, const T& val) {
    if (addr < 0x10000) return false;
    SIZE_T put = 0;
    if (!WriteProcessMemory(proc, reinterpret_cast<LPVOID>(addr), &val, sizeof(T), &put))
        return false;
    return put == sizeof(T);
}

// resolve a cadeia e devolve o endereco do campo 'vida' no processo alvo
static bool resolveVidaAddr(HANDLE proc, uintptr_t moduleBase, uintptr_t& vidaAddr) {
    uintptr_t jogoPtr = 0;
    if (!readMem(proc, moduleBase + cfg::RVA_G_JOGO, jogoPtr)) return false; // le g_jogo
    if (jogoPtr == 0) return false; // ainda nao inicializado
    uintptr_t jogadorPtr = 0;
    if (!readMem(proc, jogoPtr + cfg::OFF_JOGADOR, jogadorPtr)) return false; // +0x08
    if (jogadorPtr == 0) return false;
    vidaAddr = jogadorPtr + cfg::OFF_VIDA; // +0x10
    return true;
}

int main(int argc, char** argv) {
    DWORD pid = 0;
    if (argc >= 2) pid = static_cast<DWORD>(strtoul(argv[1], nullptr, 10));
    if (pid == 0) pid = findPidByName(cfg::TARGET_NAME);
    if (pid == 0) { printf("Processo alvo nao encontrado.\n"); return 1; }

    bool doSet = (argc >= 4 && _stricmp(argv[2], "set") == 0);
    int setVal = doSet ? atoi(argv[3]) : 0;

    DWORD access = PROCESS_QUERY_INFORMATION | PROCESS_VM_READ;
    if (doSet) access |= PROCESS_VM_WRITE | PROCESS_VM_OPERATION;

    Handle proc{ OpenProcess(access, FALSE, pid) };
    if (!proc) { printf("OpenProcess falhou (erro %lu). Rode como admin se necessario.\n", GetLastError()); return 1; }

    uintptr_t base = getModuleBase(pid, cfg::TARGET_NAME);
    if (base == 0) { printf("Nao achei o modulo %s no processo %lu.\n", cfg::TARGET_NAME, pid); return 1; }

    printf("PID=%lu  base=0x%p  &g_jogo=0x%p\n",
           pid, reinterpret_cast<void*>(base), reinterpret_cast<void*>(base + cfg::RVA_G_JOGO));

    if (doSet) {
        uintptr_t vidaAddr = 0;
        if (!resolveVidaAddr(proc.h, base, vidaAddr)) { printf("Falha ao resolver a cadeia.\n"); return 1; }
        if (!writeMem(proc.h, vidaAddr, setVal)) { printf("Escrita falhou.\n"); return 1; }
        printf("Escrevi vida=%d em 0x%p\n", setVal, reinterpret_cast<void*>(vidaAddr));
        return 0;
    }

    printf("Lendo vida ao vivo (Ctrl+C para sair):\n");
    for (int i = 0; i < 15; i++) {
        uintptr_t vidaAddr = 0;
        int vida = 0;
        if (resolveVidaAddr(proc.h, base, vidaAddr) && readMem(proc.h, vidaAddr, vida)) {
            printf("  vida = %3d   (endereco 0x%p)\r", vida, reinterpret_cast<void*>(vidaAddr));
        } else {
            printf("  (cadeia nao resolvida ainda)       \r");
        }
        fflush(stdout);
        Sleep(1000);
    }
    printf("\nFim.\n");
    return 0;
}
