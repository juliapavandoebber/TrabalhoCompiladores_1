#include <stdlib.h>
#include <string.h>
#include "arvore.h"

NoAST* no_criar(const char *rotulo) {
    NoAST *no = (NoAST*) malloc(sizeof(NoAST));
    if (!no) return NULL;
    strncpy(no->rotulo, rotulo, sizeof(no->rotulo) - 1);
    no->rotulo[sizeof(no->rotulo) - 1] = '\0';
    no->n_filhos = 0;
    return no;
}

void no_add_filho(NoAST *pai, NoAST *filho) {
    if (!pai || !filho) return;
    if (pai->n_filhos >= MAX_FILHOS) return;
    pai->filhos[pai->n_filhos++] = filho;
}

/* Imprime recursivamente usando prefixos acumulados, no mesmo espirito do comando "tree" */
static void imprimir_recursivo(NoAST *no, FILE *saida, const char *prefixo, int eh_ultimo) {
    int i;
    char novo_prefixo[512];

    if (!no) return;

    fprintf(saida, "%s%s%s\n", prefixo, eh_ultimo ? "\xE2\x94\x94\xE2\x94\x80\xE2\x94\x80 " : "\xE2\x94\x9C\xE2\x94\x80\xE2\x94\x80 ", no->rotulo);

    snprintf(novo_prefixo, sizeof(novo_prefixo), "%s%s", prefixo,
             eh_ultimo ? "    " : "\xE2\x94\x82   ");

    for (i = 0; i < no->n_filhos; i++) {
        imprimir_recursivo(no->filhos[i], saida, novo_prefixo, i == no->n_filhos - 1);
    }
}

void arvore_imprimir(NoAST *raiz, FILE *saida) {
    int i;
    if (!saida || !raiz) return;

    fprintf(saida, "%s\n", raiz->rotulo);
    for (i = 0; i < raiz->n_filhos; i++) {
        imprimir_recursivo(raiz->filhos[i], saida, "", i == raiz->n_filhos - 1);
    }
}

void arvore_liberar(NoAST *raiz) {
    int i;
    if (!raiz) return;
    for (i = 0; i < raiz->n_filhos; i++) {
        arvore_liberar(raiz->filhos[i]);
    }
    free(raiz);
}
