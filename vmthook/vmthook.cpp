/* VMT hook — troca uma entrada na vtable de um objeto C++ pelo nosso código.
 *
 * É a técnica usada para hookar interfaces COM como IDXGISwapChain::Present
 * (base de overlay/ESP). Aqui, num objeto próprio com funções virtuais, para
 * poder comprovar que o desvio funciona e que a original é restaurável.
 *
 * Build: cl /nologo /EHsc vmthook.cpp
 */
#include <windows.h>
#include <cstdio>

/* objeto com vtable, como uma interface de engine ou COM */
struct Entidade {
    virtual int getVida()        { return 100; }
    virtual const char* getNome() { return "Inimigo"; }
};

/* na convenção x64, um método vira funcao com 'this' no 1o argumento (rcx) */
typedef int (*getVida_t)(void* self);

static getVida_t original_getVida = nullptr;

int hooked_getVida(void* self) {
    int v = original_getVida(self);  /* chama a original via ponteiro salvo */
    printf("   [hook] getVida original = %d; retornando 1\n", v);
    return 1;
}

/* troca a entrada 'index' da vtable de 'obj' por 'hook'; salva a original */
static bool vmtSwap(void* obj, int index, void* hook, void** origOut) {
    void** vtable = *(void***)obj;   /* 1o membro do objeto = ponteiro para a vtable */
    DWORD oldProt;
    if (!VirtualProtect(&vtable[index], sizeof(void*), PAGE_READWRITE, &oldProt)) return false;
    if (origOut) *origOut = vtable[index];
    vtable[index] = hook;
    VirtualProtect(&vtable[index], sizeof(void*), oldProt, &oldProt);
    return true;
}

int main() {
    Entidade e;
    Entidade* p = &e;

    printf("antes do hook : getVida() = %d\n", p->getVida());

    if (!vmtSwap(p, 0, (void*)hooked_getVida, (void**)&original_getVida)) {
        printf("vmtSwap falhou (erro %lu)\n", GetLastError());
        return 1;
    }
    printf("depois do hook: getVida() = %d\n", p->getVida());

    vmtSwap(p, 0, (void*)original_getVida, nullptr);  /* restaura */
    printf("restaurado    : getVida() = %d\n", p->getVida());
    return 0;
}
