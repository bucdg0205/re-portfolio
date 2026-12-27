/* Alvo 2: funcao de dano explicita, para demonstrar PATCH de instrucao.
   aplicar_dano() tira 1 de vida a cada ciclo. A tecnica e achar a instrucao
   que escreve a vida e neutraliza-la (NOP), em vez de reescrever o valor. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

typedef struct {
    char nome[16];   /* 0x00 */
    int  vida;       /* 0x10 */
    int  municao;    /* 0x14 */
} Jogador;

static void aplicar_dano(Jogador* j) {
    j->vida = j->vida - 1;        /* <- instrucao-alvo do patch */
    if (j->vida < 0) j->vida = 0;
}

Jogador* g_jogador = NULL;

int main(void) {
    Jogador* p = (Jogador*)malloc(sizeof(Jogador));
    strcpy_s(p->nome, sizeof(p->nome), "Heroi");
    p->vida = 1000;
    p->municao = 50;
    g_jogador = p;

    printf("=== ALVO 2 (patch) ===\nPID=%lu\n", GetCurrentProcessId());
    fflush(stdout);

    for (;;) {
        aplicar_dano(p);
        printf("vida = %d    \r", p->vida);
        fflush(stdout);
        Sleep(500);
    }
    return 0;
}
