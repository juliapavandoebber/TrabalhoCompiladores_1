#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include "token.h"
#include "arvore.h"

/* Prepara o parser para analisar o vetor de tokens validos produzido pelo lexico */
void parser_iniciar(Token *tokens, int quantidade);

/*
 * Executa a analise sintatica descendente recursiva.
 * Retorna a raiz da arvore sintatica (arvore de analise / parse tree).
 * "quantidade_erros" recebe o numero de erros sintaticos encontrados.
 */
NoAST* parser_executar(int *quantidade_erros);

/* Imprime, um por linha, todos os erros sintaticos encontrados na ultima execucao */
void parser_imprimir_erros(FILE *saida);

#endif
