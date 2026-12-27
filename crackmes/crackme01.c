#include <stdio.h>
#include <string.h>

int main(void) {
    char buf[64];
    printf("Digite a senha: ");
    if (scanf("%63s", buf) == 1 && strcmp(buf, "JOVIZEIRA2026") == 0) {
        printf("Acesso liberado!\n");
        return 0;
    }
    printf("Negado.\n");
    return 1;
}
