#include <string.h>
#include "tabela_simbolos.h"

static Simbolo tabela[MAX_SIMBOLOS];
static int n_simbolos = 0;

void tabela_simbolos_iniciar(void) {
    n_simbolos = 0;
}

/* Procura um identificador ja existente na tabela; retorna o indice ou -1 */
static int buscar(const char *nome) {
    int i;
    for (i = 0; i < n_simbolos; i++) {
        if (strcmp(tabela[i].nome, nome) == 0) {
            return i;
        }
    }
    return -1;
}

void tabela_simbolos_inserir(const char *nome, const char *tipo, int linha) {
    int i = buscar(nome);

    if (i == -1) {
        if (n_simbolos >= MAX_SIMBOLOS) return;
        i = n_simbolos++;
        strncpy(tabela[i].nome, nome, sizeof(tabela[i].nome) - 1);
        tabela[i].nome[sizeof(tabela[i].nome) - 1] = '\0';
        strcpy(tabela[i].tipo, tipo ? tipo : "indefinido");
        tabela[i].linha_decl = linha;
        tabela[i].ocorrencias = 0;
    }

    if (tipo != NULL) {
        strncpy(tabela[i].tipo, tipo, sizeof(tabela[i].tipo) - 1);
        tabela[i].tipo[sizeof(tabela[i].tipo) - 1] = '\0';
    }

    tabela[i].ocorrencias++;
}

int tabela_simbolos_quantidade(void) {
    return n_simbolos;
}

void tabela_simbolos_imprimir(FILE *saida) {
    int i;
    if (!saida) return;

    fprintf(saida, "%-20s | %-12s | %-8s | %-12s\n", "Nome", "Tipo", "1a Linha", "Ocorrencias");
    fprintf(saida, "---------------------+--------------+----------+-------------\n");

    for (i = 0; i < n_simbolos; i++) {
        fprintf(saida, "%-20s | %-12s | %-8d | %-12d\n",
                tabela[i].nome, tabela[i].tipo, tabela[i].linha_decl, tabela[i].ocorrencias);
    }

    if (n_simbolos == 0) {
        fprintf(saida, "(nenhum identificador encontrado)\n");
    }
}
