/* Alvo de treino para injecao: so fica vivo imprimindo o PID. */
#include <stdio.h>
#include <windows.h>

int main(void) {
    printf("=== ALVO 3 (injecao) ===\n");
    printf("PID = %lu\n", GetCurrentProcessId());
    printf("Aguardando injecao... Ctrl+C para sair.\n");
    fflush(stdout);
    for (;;) Sleep(1000);
    return 0;
}
