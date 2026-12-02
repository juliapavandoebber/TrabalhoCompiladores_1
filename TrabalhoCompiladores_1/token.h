#ifndef TOKEN_H
#define TOKEN_H

#define MAX_LEXEMA 100

/* 15 classes de tokens reconhecidas pelo analisador lexico da linguagem Pakao.
 * A classe so e usada na impressao da Tabela 1; o codigo que o parser recebe e
 * o token declarado no yacc (arquivo gerado trab_1.tab.h). O prefixo CL_ evita
 * colisao com os nomes TK_ definidos pelo bison. */
typedef enum {
    CL_RESERVADA,
    CL_IDENTIFICADOR,
    CL_INTEIRO,
    CL_REAL,
    CL_STRING,
    CL_CHAR,
    CL_OP_ARITMETICO,
    CL_OP_RELACIONAL,
    CL_OP_LOGICO,
    CL_OP_ATRIBUICAO,
    CL_OP_BITWISE,
    CL_PARENTESES,
    CL_CHAVES,
    CL_COLCHETES,
    CL_PONTUACAO
} ClasseToken;

/* Atributos lexicos de um token, transportados ate as acoes semanticas do yacc
 * atraves do yylval (ver %union em trab_1.y). */
typedef struct {
    char lexema[MAX_LEXEMA];
    int  linha;
    int  coluna;
} InfoToken;

/* No da lista encadeada usada para montar a Tabela 1 (tokens validos) */
typedef struct TokenNode {
    char lexema[MAX_LEXEMA];
    char classe[24];
    int  linha;
    int  coluna;
    struct TokenNode *prox;
} TokenNode;

/* No da lista encadeada usada para montar a Tabela 3 (erros lexicos) */
typedef struct ErroLexNode {
    char lexema[MAX_LEXEMA];
    char motivo[80];
    int  linha;
    int  coluna;
    struct ErroLexNode *prox;
} ErroLexNode;

#endif
