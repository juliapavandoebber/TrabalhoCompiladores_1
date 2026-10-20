#ifndef ARVORE_H
#define ARVORE_H

#include <stdio.h>

#define MAX_FILHOS 64

typedef struct NoAST {
    char rotulo[160];
    struct NoAST *filhos[MAX_FILHOS];
    int n_filhos;
} NoAST;

/* Cria um no da arvore sintatica com o rotulo informado (nome de regra ou lexema de terminal) */
NoAST* no_criar(const char *rotulo);

/* Anexa "filho" como filho de "pai". Nos NULL sao ignorados (recuperacao de erro sintatico) */
void no_add_filho(NoAST *pai, NoAST *filho);

/* Imprime a arvore em formato de diretorio (estilo "tree") no arquivo de saida */
void arvore_imprimir(NoAST *raiz, FILE *saida);

/* Libera toda a memoria alocada para a arvore */
void arvore_liberar(NoAST *raiz);

#endif
