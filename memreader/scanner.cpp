// scanner — localizador de valor na memoria de um processo (estilo Cheat Engine).
// Acha o endereco de um inteiro SEM conhecer offset nem pointer chain:
//   1) "scan" varre toda a memoria commitada e guarda os enderecos cujo valor bate.
//   2) "next" relê os candidatos e mantem so os que agora batem com o novo valor.
// Repetindo "next" com o valor mudando, os candidatos convergem para o endereco real.
// Alvo de treino proprio.
//
// Uso:
//   scanner.exe <pid> scan <valor>   # primeira varredura
//   scanner.exe <pid> next <valor>   # refina a varredura anterior
//   scanner.exe <pid> list           # mostra os candidatos atuais
// Build: cl /nologo /EHsc /W4 scanner.cpp
#include <windows.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <vector>
#include <string>

static const char* STATE = "scan_state.txt";

struct Handle {
    HANDLE h{ nullptr };
    explicit Handle(HANDLE x = nullptr) : h(x) {}
    ~Handle() { if (h && h != INVALID_HANDLE_VALUE) CloseHandle(h); }
    Handle(const Handle&) = delete; Handle& operator=(const Handle&) = delete;
    explicit operator bool() const { return h && h != INVALID_HANDLE_VALUE; }
};

static bool readable(const MEMORY_BASIC_INFORMATION& mbi) {
    if (mbi.State != MEM_COMMIT) return false;
    if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
    DWORD p = mbi.Protect & 0xFF;
    return p == PAGE_READONLY || p == PAGE_READWRITE || p == PAGE_WRITECOPY ||
           p == PAGE_EXECUTE_READ || p == PAGE_EXECUTE_READWRITE || p == PAGE_EXECUTE_WRITECOPY;
}

static void saveState(const std::vector<uintptr_t>& v) {
    FILE* f = nullptr; fopen_s(&f, STATE, "w");
    if (!f) return;
    for (uintptr_t a : v) fprintf(f, "%llx\n", (unsigned long long)a);
    fclose(f);
}

static std::vector<uintptr_t> loadState() {
    std::vector<uintptr_t> v; FILE* f = nullptr; fopen_s(&f, STATE, "r");
    if (!f) return v;
    char line[64];
    while (fgets(line, sizeof(line), f)) {
        unsigned long long a = strtoull(line, nullptr, 16);
        if (a) v.push_back((uintptr_t)a);
    }
    fclose(f);
    return v;
}

// varre toda a memoria commitada legivel procurando 'target' (int 32 bits)
static std::vector<uintptr_t> fullScan(HANDLE proc, int target, size_t cap) {
    std::vector<uintptr_t> hits;
    MEMORY_BASIC_INFORMATION mbi{};
    uintptr_t addr = 0;
    std::vector<unsigned char> buf;
    while (VirtualQueryEx(proc, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi)) == sizeof(mbi)) {
        uintptr_t regionBase = reinterpret_cast<uintptr_t>(mbi.BaseAddress);
        SIZE_T regionSize = mbi.RegionSize;
        if (readable(mbi)) {
            if (buf.size() < regionSize) buf.resize(regionSize);
            SIZE_T got = 0;
            if (ReadProcessMemory(proc, mbi.BaseAddress, buf.data(), regionSize, &got) && got >= sizeof(int)) {
                for (SIZE_T i = 0; i + sizeof(int) <= got; i += sizeof(int)) {
                    int v; memcpy(&v, buf.data() + i, sizeof(int));
                    if (v == target) {
                        hits.push_back(regionBase + i);
                        if (hits.size() >= cap) return hits;
                    }
                }
            }
        }
        addr = regionBase + regionSize;
        if (addr == 0) break; // wrap-around guard
    }
    return hits;
}

int main(int argc, char** argv) {
    if (argc < 3) { printf("uso: scanner.exe <pid> scan|next|list [valor]\n"); return 1; }
    DWORD pid = (DWORD)strtoul(argv[1], nullptr, 10);
    std::string mode = argv[2];

    Handle proc{ OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid) };
    if (!proc) { printf("OpenProcess falhou (%lu).\n", GetLastError()); return 1; }

    if (mode == "list") {
        auto v = loadState();
        printf("%zu candidatos:\n", v.size());
        for (size_t i = 0; i < v.size() && i < 20; i++)
            printf("  0x%p\n", reinterpret_cast<void*>(v[i]));
        return 0;
    }

    if (argc < 4) { printf("falta o valor.\n"); return 1; }
    int val = atoi(argv[3]);

    if (mode == "scan") {
        auto hits = fullScan(proc.h, val, 500000);
        saveState(hits);
        printf("scan de %d: %zu candidatos encontrados.\n", val, hits.size());
        return 0;
    }

    if (mode == "next") {
        auto prev = loadState();
        std::vector<uintptr_t> keep;
        for (uintptr_t a : prev) {
            int v; SIZE_T got = 0;
            if (ReadProcessMemory(proc.h, reinterpret_cast<LPCVOID>(a), &v, sizeof(v), &got) &&
                got == sizeof(v) && v == val)
                keep.push_back(a);
        }
        saveState(keep);
        printf("next=%d: %zu -> %zu candidatos.\n", val, prev.size(), keep.size());
        if (keep.size() <= 5)
            for (uintptr_t a : keep) printf("  0x%p\n", reinterpret_cast<void*>(a));
        return 0;
    }

    printf("modo desconhecido: %s\n", mode.c_str());
    return 1;
}
