#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "arvore.h"

NoAST* no_criar(const char *rotulo, int linha) {
    NoAST *no = (NoAST*) malloc(sizeof(NoAST));
    if (!no) return NULL;

    strncpy(no->rotulo, rotulo ? rotulo : "?", sizeof(no->rotulo) - 1);
    no->rotulo[sizeof(no->rotulo) - 1] = '\0';
    no->tipo[0] = '\0';
    no->linha = linha;
    no->eh_constante = 0;
    no->valor = 0.0;
    no->n_filhos = 0;
    return no;
}

NoAST* no_regra(const char *rotulo, int linha, int n_filhos, ...) {
    NoAST *no = no_criar(rotulo, linha);
    va_list argumentos;
    int i;

    va_start(argumentos, n_filhos);
    for (i = 0; i < n_filhos; i++) {
        no_add_filho(no, va_arg(argumentos, NoAST*));
    }
    va_end(argumentos);
    return no;
}

void no_set_tipo(NoAST *no, const char *tipo) {
    if (!no || !tipo) return;
    strncpy(no->tipo, tipo, sizeof(no->tipo) - 1);
    no->tipo[sizeof(no->tipo) - 1] = '\0';
}

void no_set_constante(NoAST *no, double valor) {
    if (!no) return;
    no->eh_constante = 1;
    no->valor = valor;
}

void no_copiar_atributos(NoAST *destino, const NoAST *origem) {
    if (!destino || !origem) return;
    no_set_tipo(destino, origem->tipo);
    destino->eh_constante = origem->eh_constante;
    destino->valor = origem->valor;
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
    char novo_prefixo[512];
    int i;

    if (!no) return;

    fprintf(saida, "%s%s", prefixo, eh_ultimo ? "\\-- " : "|-- ");
    imprimir_rotulo(no, saida);

    snprintf(novo_prefixo, sizeof(novo_prefixo), "%s%s", prefixo, eh_ultimo ? "    " : "|   ");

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
