#ifndef ARVORE_H
#define ARVORE_H

#include <stdio.h>

#define MAX_FILHOS 64

typedef struct NoAST {
    char rotulo[160];
    char tipo[20];      /* atributo sintetizado "tipo" calculado pela analise semantica */
    struct NoAST *filhos[MAX_FILHOS];
    int n_filhos;
} NoAST;

/* Cria um no da arvore sintatica com o rotulo informado (nome de regra ou lexema de terminal) */
NoAST* no_criar(const char *rotulo);

/* Define o atributo sintetizado "tipo" do no (usado pela gramatica de atributos) */
void no_set_tipo(NoAST *no, const char *tipo);

/* Anexa "filho" como filho de "pai". Nos NULL sao ignorados (recuperacao de erro sintatico) */
void no_add_filho(NoAST *pai, NoAST *filho);

/* Imprime a arvore em formato de diretorio (estilo "tree") no arquivo de saida */
void arvore_imprimir(NoAST *raiz, FILE *saida);

/* Libera toda a memoria alocada para a arvore */
void arvore_liberar(NoAST *raiz);

#endif
