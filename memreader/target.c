/* Alvo de treino: mantem um Jogador na memoria via a mesma pointer chain estudada.
   g_jogo (global) -> (+0x08) jogador -> (+0x10) vida.
   Fica vivo mudando a vida a cada segundo, e imprime seus proprios enderecos
   para conferencia (um alvo real nao faz isso; aqui e so para validar o leitor). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

typedef struct {
    char nome[16];   /* offset 0x00 */
    int  vida;       /* offset 0x10 */
    int  municao;    /* offset 0x14 */
} Jogador;

typedef struct {
    int      placar;   /* offset 0x00 */
    int      _pad;     /* offset 0x04 */
    Jogador* jogador;  /* offset 0x08 */
} Jogo;

Jogo* g_jogo = NULL;  /* base da pointer chain (RVA fixo por build) */

int main(void) {
    Jogador* p = (Jogador*)malloc(sizeof(Jogador));
    strcpy_s(p->nome, sizeof(p->nome), "Heroi");
    p->vida = 100;
    p->municao = 30;

    Jogo* jg = (Jogo*)malloc(sizeof(Jogo));
    jg->placar = 0;
    jg->jogador = p;

    g_jogo = jg;

    HMODULE h = GetModuleHandleA(NULL);
    unsigned long long rva = (unsigned long long)((char*)&g_jogo - (char*)h);
    printf("=== ALVO DE TREINO ===\n");
    printf("PID        = %lu\n", GetCurrentProcessId());
    printf("module base= %p\n", (void*)h);
    printf("&g_jogo    = %p  (RVA = 0x%llx)\n", (void*)&g_jogo, rva);
    printf("jogador    = %p\n", (void*)p);
    printf("&vida      = %p\n", (void*)&p->vida);
    printf("Mantendo vivo; vida muda a cada segundo. Ctrl+C para sair.\n\n");

    for (int t = 0; ; t++) {
        p->vida = 100 - (t % 100);
        printf("vida atual = %3d   \r", p->vida);
        fflush(stdout);
        Sleep(1000);
    }
    return 0;
}
