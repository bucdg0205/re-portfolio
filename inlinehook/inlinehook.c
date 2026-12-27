/* Inline (trampoline) hook em x64, num alvo proprio de console.
 *
 * Tecnica:
 *  - Sobrescreve o inicio da funcao alvo com um 'jmp' (rel32, 5 bytes) para o hook.
 *  - Salva os bytes originais (STOLEN) num "trampolim" executavel, seguido de um
 *    'jmp' absoluto (14 bytes) de volta para alvo+STOLEN, para que o hook ainda
 *    consiga executar o inicio original e continuar a funcao.
 *
 * STOLEN precisa ser >= 5 (tamanho do jmp rel32) e cair em fronteira de instrucao.
 * Confirmado via dumpbin no prologo de 'alvo' deste build (ver README).
 *
 * Build: cl /nologo /Od inlinehook.c /link /INCREMENTAL:NO
 *   (/Od = sem otimizacao, prologo previsivel; /INCREMENTAL:NO = &alvo e a funcao
 *    real, nao um thunk de incremental-link)
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

typedef int (*alvo_t)(int, int);

/* funcao que vamos interceptar */
__declspec(noinline) int alvo(int a, int b) {
    return a + b;
}

#define STOLEN 8  /* bytes roubados do prologo (instrucoes completas, >=5) */

static alvo_t original_via_tramp = NULL; /* chama o inicio original + resto da funcao */

/* nosso hook: usa o original (via trampolim) e intervem no resultado */
int hooked_alvo(int a, int b) {
    int orig = original_via_tramp(a, b);
    return orig + 1000;
}

static int install_inline_hook(void* target, void* hook) {
    BYTE* t = (BYTE*)target;

    /* 1) trampolim: STOLEN bytes originais + jmp ABSOLUTO (14 bytes) de volta */
    BYTE* tramp = (BYTE*)VirtualAlloc(NULL, STOLEN + 14, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!tramp) return 0;
    memcpy(tramp, t, STOLEN);
    tramp[STOLEN + 0] = 0xFF;  /* jmp qword ptr [rip+0] */
    tramp[STOLEN + 1] = 0x25;
    DWORD zero = 0;
    memcpy(tramp + STOLEN + 2, &zero, 4);
    void* backAddr = t + STOLEN;              /* continua logo apos os bytes roubados */
    memcpy(tramp + STOLEN + 6, &backAddr, 8);
    original_via_tramp = (alvo_t)tramp;

    /* 2) patch no alvo: jmp rel32 para o hook, NOP no resto dos STOLEN */
    DWORD oldProt;
    if (!VirtualProtect(t, STOLEN, PAGE_EXECUTE_READWRITE, &oldProt)) return 0;
    int32_t rel = (int32_t)((BYTE*)hook - (t + 5));  /* alvo e hook no mesmo modulo: cabe em rel32 */
    t[0] = 0xE9;
    memcpy(t + 1, &rel, 4);
    for (int i = 5; i < STOLEN; i++) t[i] = 0x90;    /* NOP preenche sobra */
    VirtualProtect(t, STOLEN, oldProt, &oldProt);
    FlushInstructionCache(GetCurrentProcess(), t, STOLEN);
    return 1;
}

int main(void) {
    printf("antes do hook : alvo(2,3) = %d\n", alvo(2, 3));

    if (!install_inline_hook((void*)alvo, (void*)hooked_alvo)) {
        printf("hook falhou (erro %lu)\n", GetLastError());
        return 1;
    }

    printf("depois do hook: alvo(2,3) = %d   (esperado 1005 = 5 via trampolim + 1000)\n", alvo(2, 3));
    printf("so o trampolim: original_via_tramp(2,3) = %d   (esperado 5)\n", original_via_tramp(2, 3));
    return 0;
}
