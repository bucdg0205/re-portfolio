#include <stdio.h>
#include <string.h>

/* Nivel 3: transformacao que VARIA por posicao.
   correto: buf[i] ^ (0x3A + i) == chave[i]
   logo:    buf[i] = chave[i] ^ (0x3A + i)
   Como a chave muda a cada byte, nao da pra "ver" a senha nem no XOR fixo. */
int main(void) {
    char buf[64];
    printf("Digite a senha: ");
    if (scanf("%63s", buf) != 1) { printf("Negado.\n"); return 1; }

    unsigned char chave[] = { 0x6A, 0x0B, 0x75, 0x73, 0x6A, 0x0C, 0x12, 0x74 };
    int n = 8;
    if ((int)strlen(buf) != n) { printf("Negado.\n"); return 1; }

    int ok = 1;
    for (int i = 0; i < n; i++) {
        if (((unsigned char)buf[i] ^ (0x3A + i)) != chave[i]) ok = 0;
    }
    printf(ok ? "Acesso liberado!\n" : "Negado.\n");
    return ok ? 0 : 1;
}
