#ifndef SINTATICO_H
#define SINTATICO_H

#include <stdio.h>
#include "arvore.h"

/* Executa o parser gerado pelo yacc (yyparse) junto com as acoes semanticas.
 * Devolve a raiz da arvore sintatica, ou NULL se ela nao pode ser construida. */
NoAST* sintatico_executar(void);

/* Quantidade de erros sintaticos detectados na ultima execucao */
int sintatico_quantidade_erros(void);

/* Lista os erros sintaticos, um por linha, apontando a linha de cada ocorrencia */
void sintatico_imprimir_erros(FILE *saida);

#endif
