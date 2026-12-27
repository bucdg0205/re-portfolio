/* Teste isolado do motor aobscan, com buffer conhecido.
 * Build: cl /nologo /W4 test_aob.c
 */
#include <stdio.h>
#include "aobscan.h"

/* offsets:        0    1    2    3    4    5    6    7    8    9 */
static const uint8_t buf[] = {
    0x00,0x11,0x48,0x8B,0x05,0x10,0xFF,0xC8,0x22,0x33
};

static int falhas = 0;

static void checa(const char* nome, long got, long esperado) {
    if (got == esperado) {
        printf("[ok]    %s -> offset %ld\n", nome, got);
    } else {
        printf("[FALHA] %s -> offset %ld, esperado %ld\n", nome, got, esperado);
        falhas++;
    }
}

int main(void) {
    size_t n = sizeof(buf);

    checa("exato \"48 8B 05 10\"",      aob_find(buf, n, "48 8B 05 10"), 2);
    checa("wildcard \"48 8B ?? 10\"",   aob_find(buf, n, "48 8B ?? 10"), 2);
    checa("wildcard curto \"48 8B ? 10\"", aob_find(buf, n, "48 8B ? 10"), 2);
    checa("fim \"FF C8\"",              aob_find(buf, n, "FF C8"), 6);
    checa("inicio \"00 11\"",           aob_find(buf, n, "00 11"), 0);
    checa("so curingas \"?? ?? 05\"",   aob_find(buf, n, "?? ?? 05"), 2);
    checa("ausente \"DE AD\"",          aob_find(buf, n, "DE AD"), -1);
    checa("padrao invalido \"ZZ\"",     aob_find(buf, n, "ZZ"), -2);
    checa("maior que buffer",           aob_find(buf, n, "00 11 48 8B 05 10 FF C8 22 33 44"), -1);

    printf("\n%s (%d falha(s))\n", falhas == 0 ? "TODOS OS TESTES PASSARAM" : "HOUVE FALHAS", falhas);
    return falhas == 0 ? 0 : 1;
}
