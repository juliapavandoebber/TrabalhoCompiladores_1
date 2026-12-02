#ifndef LEXICO_H
#define LEXICO_H

#include <stdio.h>
#include "token.h"

/* Linha corrente do arquivo fonte, mantida pelo analisador lexico */
extern int linha;

/* Linha do ultimo token entregue ao parser (usada para localizar erros sintaticos) */
extern int linha_token;

/* Varre o arquivo inteiro apenas para montar as Tabelas 1 e 3 (1a passagem) */
void lexico_varrer_arquivo(FILE *fonte);

/* Rebobina o arquivo e prepara o lexico para alimentar o parser (2a passagem) */
void lexico_preparar_parsing(FILE *fonte);

/* Tabela 1: todos os tokens validos, na ordem de leitura */
void lexico_imprimir_tabela_tokens(FILE *saida);

/* Tabela 3: erros lexicos com lexema, motivo, linha e coluna */
void lexico_imprimir_tabela_erros(FILE *saida);

/* Lista os erros lexicos em uma linha cada (tipo do erro + linha) */
void lexico_listar_erros(FILE *saida);

int lexico_quantidade_erros(void);

#endif
