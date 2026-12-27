/* Alvo de treino para hook: chama Sleep (importada de kernel32) num laco.
   Vamos interceptar essa Sleep via IAT hook a partir de uma DLL injetada. */
#include <stdio.h>
#include <windows.h>

int main(void) {
    printf("=== ALVO 4 (hook IAT) ===\n");
    printf("PID = %lu\n", GetCurrentProcessId());
    printf("Chamando Sleep em laco... Ctrl+C para sair.\n");
    fflush(stdout);
    int i = 0;
    for (;;) {
        Sleep(1000);            /* chamada que sera interceptada */
        printf("tick %d   \r", ++i);
        fflush(stdout);
    }
    return 0;
}
