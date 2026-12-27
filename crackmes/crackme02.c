#include <stdio.h>
#include <string.h>

int main(void) {
    char buf[64];
    printf("Digite a senha: ");
    if (scanf("%63s", buf) != 1) { printf("Negado.\n"); return 1; }

    /* a senha NAO aparece como texto no binario:
       cada byte correto = chave[i] XOR 0x5B, conferido byte a byte */
    unsigned char chave[] = { 0x16, 0x68, 0x16, 0x6B, 0x09, 0x02, 0x6F, 0x69 };
    int n = 8;

    if ((int)strlen(buf) != n) { printf("Negado.\n"); return 1; }

    int ok = 1;
    for (int i = 0; i < n; i++) {
        if (((unsigned char)buf[i] ^ 0x5B) != chave[i]) ok = 0;
    }

    printf(ok ? "Acesso liberado!\n" : "Negado.\n");
    return ok ? 0 : 1;
}
