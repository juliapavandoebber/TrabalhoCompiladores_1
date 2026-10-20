%{
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "token.h"
#include "tabela_simbolos.h"
#include "arvore.h"
#include "parser.h"

#define MAX_TOKENS 8192

int linha = 1;
int coluna = 1;
FILE *arquivo_saida = NULL;

/* Tabela 1: lista encadeada com todos os tokens validos (palavras reservadas,
 * identificadores, literais, operadores e pontuacao), na ordem de leitura. */
TokenNode *inicio = NULL;
TokenNode *fim = NULL;

/* Tabela 3: lista encadeada exclusiva para os erros lexicos encontrados. */
ErroLexNode *inicio_erro = NULL;
ErroLexNode *fim_erro = NULL;

/* Vetor de tokens validos, consumido pelo analisador sintatico (parser.c). */
Token vetor_tokens[MAX_TOKENS];
int n_vetor_tokens = 0;

/* Guarda o tipo (int, float, ...) lido mais recentemente, para associar o
 * tipo declarado ao identificador que vem logo em seguida na tabela de simbolos. */
char aguardando_tipo[20] = "";

int eh_palavra_tipo(const char *lex) {
    static const char *tipos[] = {"int", "float", "double", "long", "bool", "char", "string", "void", NULL};
    int i;
    for (i = 0; tipos[i] != NULL; i++) {
        if (strcmp(lex, tipos[i]) == 0) return 1;
    }
    return 0;
}

void adicionar_token(const char* lexema, TipoToken tipo, const char* classe) {
    TokenNode *novo = (TokenNode*) malloc(sizeof(TokenNode));
    strncpy(novo->lexema, lexema, MAX_LEXEMA - 1);
    novo->lexema[MAX_LEXEMA - 1] = '\0';
    strncpy(novo->classe, classe, sizeof(novo->classe) - 1);
    novo->classe[sizeof(novo->classe) - 1] = '\0';
    novo->linha = linha;
    novo->coluna = coluna;
    novo->prox = NULL;

    if (inicio == NULL) {
        inicio = novo;
        fim = novo;
    } else {
        fim->prox = novo;
        fim = novo;
    }

    if (n_vetor_tokens < MAX_TOKENS) {
        strncpy(vetor_tokens[n_vetor_tokens].lexema, lexema, MAX_LEXEMA - 1);
        vetor_tokens[n_vetor_tokens].lexema[MAX_LEXEMA - 1] = '\0';
        vetor_tokens[n_vetor_tokens].tipo = tipo;
        vetor_tokens[n_vetor_tokens].linha = linha;
        vetor_tokens[n_vetor_tokens].coluna = coluna;
        n_vetor_tokens++;
    }
}

void registrar_erro_lexico(const char* lexema, const char* motivo) {
    ErroLexNode *novo = (ErroLexNode*) malloc(sizeof(ErroLexNode));
    strncpy(novo->lexema, lexema, MAX_LEXEMA - 1);
    novo->lexema[MAX_LEXEMA - 1] = '\0';
    strncpy(novo->motivo, motivo, sizeof(novo->motivo) - 1);
    novo->motivo[sizeof(novo->motivo) - 1] = '\0';
    novo->linha = linha;
    novo->coluna = coluna;
    novo->prox = NULL;

    if (inicio_erro == NULL) {
        inicio_erro = novo;
        fim_erro = novo;
    } else {
        fim_erro->prox = novo;
        fim_erro = novo;
    }
}

void imprimir_tabela1(FILE *saida) {
    TokenNode *atual = inicio;
    if (!saida) return;

    fprintf(saida, "%-25s | %-20s\n", "Lexema", "Token");
    fprintf(saida, "--------------------------+----------------------\n");
    while (atual != NULL) {
        fprintf(saida, "%-25s | %-20s\n", atual->lexema, atual->classe);
        atual = atual->prox;
    }
    if (inicio == NULL) {
        fprintf(saida, "(nenhum token valido encontrado)\n");
    }
}

void imprimir_tabela3(FILE *saida) {
    ErroLexNode *atual = inicio_erro;
    if (!saida) return;

    fprintf(saida, "%-20s | %-28s | %-6s | %-6s\n", "Lexema", "Motivo", "Linha", "Coluna");
    fprintf(saida, "---------------------+------------------------------+--------+--------\n");
    while (atual != NULL) {
        fprintf(saida, "%-20s | %-28s | %-6d | %-6d\n", atual->lexema, atual->motivo, atual->linha, atual->coluna);
        atual = atual->prox;
    }
    if (inicio_erro == NULL) {
        fprintf(saida, "(nenhum erro lexico encontrado)\n");
    }
}

int contar_erros_lexicos(void) {
    int n = 0;
    ErroLexNode *atual = inicio_erro;
    while (atual != NULL) { n++; atual = atual->prox; }
    return n;
}
%}

%x COMENTARIO_BLOCO

DIGITO          [0-9]
LETRA           [a-zA-Z]

IDENTIFICADOR   {LETRA}({LETRA}|{DIGITO}|"_")*
RESERVADA       ("while"|"for"|"if"|"else"|"do"|"int"|"void"|"float"|"double"|"long"|"than"|"bool"|"char"|"string"|"return"|"break"|"struct"|"type"|"static"|"const"|"def"|"import"|"try"|"catch"|"throw"|"read"|"write")
INTEIRO         ("+"|"-")?{DIGITO}+
FLOAT           {INTEIRO}*"."{DIGITO}+
STRING          \"[^\n\"]*\"
CHAR            \'({LETRA}|{DIGITO})\'
OPERADORARIT    ("+"|"-"|"\\"|":"|"x"|"."|"*"|"++"|"--")
OPERADORREL     ("=="|"!="|">"|"<"|">="|"<=")
OPERADORLOG     ("&&"|"||"|"!")
OPERADORATRIB   ("+="|"-="|"*="|"/="|"=")
OPERADORBIT     ("&"|"|"|"\^"|"~"|"<<"|">>")
SEPARADORES     (","|"."|";"|":")

%%

"/*"                { BEGIN(COMENTARIO_BLOCO); coluna += 2; }
<COMENTARIO_BLOCO>"*/"  { BEGIN(INITIAL); coluna += 2; }
<COMENTARIO_BLOCO>\n    { linha++; coluna = 1; }
<COMENTARIO_BLOCO>.     { coluna++; }

"//".* { }

{RESERVADA}     {
    adicionar_token(yytext, TK_RESERVADA, "TK_RESERVADA");
    if (eh_palavra_tipo(yytext)) {
        strncpy(aguardando_tipo, yytext, sizeof(aguardando_tipo) - 1);
        aguardando_tipo[sizeof(aguardando_tipo) - 1] = '\0';
    } else {
        aguardando_tipo[0] = '\0';
    }
    coluna += yyleng;
}
{IDENTIFICADOR} {
    adicionar_token(yytext, TK_IDENTIFICADOR, "TK_IDENTIFICADOR");
    tabela_simbolos_inserir(yytext, aguardando_tipo[0] ? aguardando_tipo : NULL, linha);
    aguardando_tipo[0] = '\0';
    coluna += yyleng;
}
{FLOAT}         { adicionar_token(yytext, TK_FLOAT, "TK_FLOAT"); coluna += yyleng; }
{INTEIRO}       { adicionar_token(yytext, TK_INTEIRO, "TK_INTEIRO"); coluna += yyleng; }
{STRING}        { adicionar_token(yytext, TK_STRING, "TK_STRING"); coluna += yyleng; }
{CHAR}          { adicionar_token(yytext, TK_CHAR, "TK_CHAR"); coluna += yyleng; }
{OPERADORARIT}  { adicionar_token(yytext, TK_OP_ARITMETICO, "TK_OP_ARITMETICO"); coluna += yyleng; }
{OPERADORREL}   { adicionar_token(yytext, TK_OP_RELACIONAL, "TK_OP_RELACIONAL"); coluna += yyleng; }
{OPERADORLOG}   { adicionar_token(yytext, TK_OP_LOGICO, "TK_OP_LOGICO"); coluna += yyleng; }
{OPERADORATRIB} { adicionar_token(yytext, TK_OP_ATRIBUICAO, "TK_OP_ATRIBUICAO"); coluna += yyleng; }
{OPERADORBIT}   { adicionar_token(yytext, TK_OP_BITWISE, "TK_OP_BITWISE"); coluna += yyleng; }
[\(\)]          { adicionar_token(yytext, TK_PARENTESES, "TK_PARENTESES"); coluna += yyleng; }
[\{\}]          { adicionar_token(yytext, TK_CHAVES, "TK_CHAVES"); coluna += yyleng; }
[\[\]]          { adicionar_token(yytext, TK_COLCHETES, "TK_COLCHETES"); coluna += yyleng; }
{SEPARADORES}   { adicionar_token(yytext, TK_PONTUACAO, "TK_PONTUACAO"); coluna += yyleng; }

{DIGITO}+({LETRA}|"_")+({LETRA}|{DIGITO}|"_")* {
    registrar_erro_lexico(yytext, "Identificador malformado");
    coluna += yyleng;
}

\"[^\"\n]*\n    {
    yytext[yyleng-1] = '\0';
    registrar_erro_lexico(yytext, "String nao fechada");
    linha++; coluna = 1;
}

{DIGITO}+"."    {
    registrar_erro_lexico(yytext, "Float sem casas decimais");
    coluna += yyleng;
}

[ \t]+          { coluna += yyleng; }

\n              { linha++; coluna = 1; }

.               {
    registrar_erro_lexico(yytext, "Caractere invalido");
    coluna += yyleng;
}

%%

int yywrap(){
    return 1;
}

int main() {
    char nome_arquivo[100];
    char nome_saida[120];
    char nome_arvore[120];
    int quantidade_erros_sintaticos = 0;
    int erros_lexicos;
    NoAST *raiz;

    printf("-----------------------------------------\n");
    printf("Digite o nome do arquivo fonte para ler:\n> ");
    scanf("%s", nome_arquivo);

    FILE *file = fopen(nome_arquivo, "r");
    if (!file) {
        printf("ERRO: O arquivo '%s' nao foi encontrado.\n", nome_arquivo);
        return 1;
    }
    yyin = file;

    tabela_simbolos_iniciar();

    sprintf(nome_saida, "saida_%s", nome_arquivo);
    arquivo_saida = fopen(nome_saida, "w");

    printf("\nProcessando analise lexica...\n");
    yylex();

    fprintf(arquivo_saida, "=================== TABELA 1: PALAVRAS RESERVADAS, IDENTIFICADORES, LITERAIS, OPERADORES E PONTUACAO ===================\n");
    imprimir_tabela1(arquivo_saida);

    fprintf(arquivo_saida, "\n=================== TABELA 2: TABELA DE SIMBOLOS ===================\n");
    tabela_simbolos_imprimir(arquivo_saida);

    fprintf(arquivo_saida, "\n=================== TABELA 3: ERROS LEXICOS ===================\n");
    imprimir_tabela3(arquivo_saida);
    erros_lexicos = contar_erros_lexicos();

    printf("Processando analise sintatica...\n");
    parser_iniciar(vetor_tokens, n_vetor_tokens);
    raiz = parser_executar(&quantidade_erros_sintaticos);

    fprintf(arquivo_saida, "\n=================== ANALISE SINTATICA ===================\n");
    if (quantidade_erros_sintaticos == 0) {
        fprintf(arquivo_saida, "Nenhum erro sintatico encontrado.\n");
    } else {
        fprintf(arquivo_saida, "Foram encontrados %d erro(s) sintatico(s):\n", quantidade_erros_sintaticos);
        parser_imprimir_erros(arquivo_saida);
    }

    if (erros_lexicos == 0 && quantidade_erros_sintaticos == 0) {
        sprintf(nome_arvore, "arvores_%s", nome_arquivo);
        FILE *arquivo_arvore = fopen(nome_arvore, "w");
        if (arquivo_arvore) {
            arvore_imprimir(raiz, arquivo_arvore);
            fclose(arquivo_arvore);
            fprintf(arquivo_saida, "\nArvore sintatica gravada em: %s\n", nome_arvore);
        }
    } else {
        fprintf(arquivo_saida, "\nArvore sintatica nao gerada (o codigo-fonte contem erros).\n");
    }

    arvore_liberar(raiz);
    fclose(file);
    if (arquivo_saida) fclose(arquivo_saida);

    printf("CONCLUIDO!\n");
    printf("Verifique o arquivo: %s\n", nome_saida);
    printf("-----------------------------------------\n");

    return 0;
}
