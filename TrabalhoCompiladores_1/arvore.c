#include <stdlib.h>
#include <string.h>
#include "arvore.h"

NoAST* no_criar(const char *rotulo) {
    NoAST *no = (NoAST*) malloc(sizeof(NoAST));
    if (!no) return NULL;
    strncpy(no->rotulo, rotulo, sizeof(no->rotulo) - 1);
    no->rotulo[sizeof(no->rotulo) - 1] = '\0';
    no->tipo[0] = '\0';
    no->n_filhos = 0;
    return no;
}

void no_set_tipo(NoAST *no, const char *tipo) {
    if (!no || !tipo) return;
    strncpy(no->tipo, tipo, sizeof(no->tipo) - 1);
    no->tipo[sizeof(no->tipo) - 1] = '\0';
}

void no_add_filho(NoAST *pai, NoAST *filho) {
    if (!pai || !filho) return;
    if (pai->n_filhos >= MAX_FILHOS) return;
    pai->filhos[pai->n_filhos++] = filho;
}

/* Nos cujo atributo sintetizado "tipo" foi calculado saem anotados com ele */
static void imprimir_rotulo(NoAST *no, FILE *saida) {
    if (no->tipo[0]) {
        fprintf(saida, "%s  {tipo: %s}\n", no->rotulo, no->tipo);
    } else {
        fprintf(saida, "%s\n", no->rotulo);
    }
}

/* Imprime recursivamente usando prefixos acumulados, no mesmo espirito do comando "tree" */
static void imprimir_recursivo(NoAST *no, FILE *saida, const char *prefixo, int eh_ultimo) {
    int i;
    char novo_prefixo[512];

    if (!no) return;

    fprintf(saida, "%s%s", prefixo, eh_ultimo ? "\xE2\x94\x94\xE2\x94\x80\xE2\x94\x80 " : "\xE2\x94\x9C\xE2\x94\x80\xE2\x94\x80 ");
    imprimir_rotulo(no, saida);

    snprintf(novo_prefixo, sizeof(novo_prefixo), "%s%s", prefixo,
             eh_ultimo ? "    " : "\xE2\x94\x82   ");

    for (i = 0; i < no->n_filhos; i++) {
        imprimir_recursivo(no->filhos[i], saida, novo_prefixo, i == no->n_filhos - 1);
    }
}

void arvore_imprimir(NoAST *raiz, FILE *saida) {
    int i;
    if (!saida || !raiz) return;

    imprimir_rotulo(raiz, saida);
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
