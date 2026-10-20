#ifndef TOKEN_H
#define TOKEN_H

/* 15 classes de tokens reconhecidas pelo analisador lexico da linguagem Pakao */
typedef enum {
    TK_RESERVADA,
    TK_IDENTIFICADOR,
    TK_INTEIRO,
    TK_FLOAT,
    TK_STRING,
    TK_CHAR,
    TK_OP_ARITMETICO,
    TK_OP_RELACIONAL,
    TK_OP_LOGICO,
    TK_OP_ATRIBUICAO,
    TK_OP_BITWISE,
    TK_PARENTESES,
    TK_CHAVES,
    TK_COLCHETES,
    TK_PONTUACAO,
    TK_EOF
} TipoToken;

#define MAX_LEXEMA 100

/* No da lista encadeada usada para montar a Tabela 1 (tokens validos) */
typedef struct TokenNode {
    char lexema[MAX_LEXEMA];
    char classe[32];
    int linha;
    int coluna;
    struct TokenNode *prox;
} TokenNode;

/* No da lista encadeada usada para montar a Tabela 3 (erros lexicos) */
typedef struct ErroLexNode {
    char lexema[MAX_LEXEMA];
    char motivo[80];
    int linha;
    int coluna;
    struct ErroLexNode *prox;
} ErroLexNode;

/* Elemento do vetor de tokens validos consumido pelo analisador sintatico */
typedef struct {
    char lexema[MAX_LEXEMA];
    TipoToken tipo;
    int linha;
    int coluna;
} Token;

#endif
