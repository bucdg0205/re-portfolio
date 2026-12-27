/* aobscan CLI: procura um padrao AOB (com wildcards) num arquivo.
 * Uso:  aobscan <arquivo> "48 8B ?? 10 FF C8"
 * Build: cl /nologo aobscan.c
 */
#include <stdio.h>
#include <stdlib.h>
#include "aobscan.h"

int main(int argc, char** argv) {
    if (argc < 3) {
        printf("uso: %s <arquivo> \"48 8B ?? 10\"\n", argv[0]);
        return 2;
    }
    FILE* f = NULL;
    fopen_s(&f, argv[1], "rb");
    if (!f) { printf("nao abriu: %s\n", argv[1]); return 2; }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); printf("arquivo vazio\n"); return 2; }
    uint8_t* data = (uint8_t*)malloc((size_t)sz);
    if (!data) { fclose(f); printf("sem memoria\n"); return 2; }
    size_t rd = fread(data, 1, (size_t)sz, f);
    fclose(f);

    /* parse uma vez, depois varre todas as ocorrencias */
    uint8_t b[AOB_MAX], m[AOB_MAX];
    int len = aob_parse(argv[2], b, m, AOB_MAX);
    if (len < 0) { free(data); printf("padrao invalido\n"); return 2; }

    long base = 0, found, total = 0;
    while (base < (long)rd) {
        found = aob_scan(data + base, rd - base, b, m, len);
        if (found < 0) break;
        printf("ocorrencia em offset 0x%lX (%ld)\n", base + found, base + found);
        total++;
        base += found + 1;
    }
    printf("%ld ocorrencia(s) do padrao de %d byte(s) em %zu bytes lidos.\n", total, len, rd);
    free(data);
    return total > 0 ? 0 : 1;
}
