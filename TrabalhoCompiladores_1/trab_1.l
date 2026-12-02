/* ==========================================================================
 * trab_1.l - Analisador lexico (lex/flex) da linguagem Pakao
 *
 * O analisador trabalha em duas passagens sobre o mesmo arquivo fonte:
 *   1a passagem (fase_tabelas = 1): percorre o fonte inteiro apenas para montar
 *      a Tabela 1 (tokens validos) e a Tabela 3 (erros lexicos);
 *   2a passagem (fase_tabelas = 0): o arquivo e rebobinado e cada token passa a
 *      ser devolvido ao analisador sintatico gerado pelo yacc (trab_1.y).
 * ========================================================================== */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "token.h"
#include "lexico.h"
#include "arvore.h"
#include "trab_1.tab.h"

int linha       = 1;
int coluna      = 1;
int linha_token = 1;

/* 1 enquanto a varredura serve apenas para montar as tabelas lexicas */
static int fase_tabelas = 1;

/* Tabela 1: lista encadeada com todos os tokens validos, na ordem de leitura */
static TokenNode *inicio_token = NULL;
static TokenNode *fim_token    = NULL;

/* Tabela 3: lista encadeada exclusiva para os erros lexicos */
static ErroLexNode *inicio_erro = NULL;
static ErroLexNode *fim_erro    = NULL;

/* Nome da classe impresso na Tabela 1 */
static const char* nome_classe(ClasseToken classe) {
    switch (classe) {
        case CL_RESERVADA:       return "TK_RESERVADA";
        case CL_IDENTIFICADOR:   return "TK_IDENTIFICADOR";
        case CL_INTEIRO:         return "TK_INTEIRO";
        case CL_REAL:            return "TK_FLOAT";
        case CL_STRING:          return "TK_STRING";
        case CL_CHAR:            return "TK_CHAR";
        case CL_OP_ARITMETICO:   return "TK_OP_ARITMETICO";
        case CL_OP_RELACIONAL:   return "TK_OP_RELACIONAL";
        case CL_OP_LOGICO:       return "TK_OP_LOGICO";
        case CL_OP_ATRIBUICAO:   return "TK_OP_ATRIBUICAO";
        case CL_OP_BITWISE:      return "TK_OP_BITWISE";
        case CL_PARENTESES:      return "TK_PARENTESES";
        case CL_CHAVES:          return "TK_CHAVES";
        case CL_COLCHETES:       return "TK_COLCHETES";
        default:                 return "TK_PONTUACAO";
    }
}

static void adicionar_token(const char *lexema, ClasseToken classe) {
    TokenNode *novo = (TokenNode*) malloc(sizeof(TokenNode));
    if (!novo) return;

    strncpy(novo->lexema, lexema, MAX_LEXEMA - 1);
    novo->lexema[MAX_LEXEMA - 1] = '\0';
    strncpy(novo->classe, nome_classe(classe), sizeof(novo->classe) - 1);
    novo->classe[sizeof(novo->classe) - 1] = '\0';
    novo->linha  = linha;
    novo->coluna = coluna;
    novo->prox   = NULL;

    if (inicio_token == NULL) inicio_token = novo;
    else                      fim_token->prox = novo;
    fim_token = novo;
}

static void registrar_erro_lexico(const char *lexema, const char *motivo) {
    ErroLexNode *novo;

    /* na 2a passagem os erros ja estao catalogados: nao duplicar */
    if (!fase_tabelas) return;

    novo = (ErroLexNode*) malloc(sizeof(ErroLexNode));
    if (!novo) return;

    strncpy(novo->lexema, lexema, MAX_LEXEMA - 1);
    novo->lexema[MAX_LEXEMA - 1] = '\0';
    strncpy(novo->motivo, motivo, sizeof(novo->motivo) - 1);
    novo->motivo[sizeof(novo->motivo) - 1] = '\0';
    novo->linha  = linha;
    novo->coluna = coluna;
    novo->prox   = NULL;

    if (inicio_erro == NULL) inicio_erro = novo;
    else                     fim_erro->prox = novo;
    fim_erro = novo;
}

/*
 * Ponto unico de saida do analisador lexico: copia os atributos do lexema para
 * o yylval (consumido pelas acoes semanticas do yacc), atualiza a posicao e
 * devolve ao parser o codigo do token.
 */
static int entregar(ClasseToken classe, int codigo) {
    strncpy(yylval.tok.lexema, yytext, MAX_LEXEMA - 1);
    yylval.tok.lexema[MAX_LEXEMA - 1] = '\0';
    yylval.tok.linha  = linha;
    yylval.tok.coluna = coluna;
    linha_token = linha;

    if (fase_tabelas) adicionar_token(yytext, classe);
    coluna += yyleng;
    return codigo;
}

/* Traduz a palavra reservada para o token correspondente da gramatica */
static int codigo_reservada(const char *lexema) {
    if (strcmp(lexema, "int")    == 0) return TK_INT;
    if (strcmp(lexema, "float")  == 0) return TK_FLOAT;
    if (strcmp(lexema, "double") == 0) return TK_DOUBLE;
    if (strcmp(lexema, "long")   == 0) return TK_LONG;
    if (strcmp(lexema, "bool")   == 0) return TK_BOOL;
    if (strcmp(lexema, "char")   == 0) return TK_CHAR;
    if (strcmp(lexema, "string") == 0) return TK_STRING;
    if (strcmp(lexema, "void")   == 0) return TK_VOID;
    if (strcmp(lexema, "if")     == 0) return TK_IF;
    if (strcmp(lexema, "else")   == 0) return TK_ELSE;
    if (strcmp(lexema, "while")  == 0) return TK_WHILE;
    if (strcmp(lexema, "for")    == 0) return TK_FOR;
    if (strcmp(lexema, "do")     == 0) return TK_DO;
    if (strcmp(lexema, "return") == 0) return TK_RETURN;
    if (strcmp(lexema, "break")  == 0) return TK_BREAK;
    if (strcmp(lexema, "import") == 0) return TK_IMPORT;
    if (strcmp(lexema, "read")   == 0) return TK_READ;
    if (strcmp(lexema, "write")  == 0) return TK_WRITE;
    if (strcmp(lexema, "def")    == 0) return TK_DEF;
    /* reservadas previstas na linguagem mas ainda sem construcao propria */
    return TK_RESERVADA_LIVRE;
}
%}

%x COMENTARIO_BLOCO

DIGITO          [0-9]
LETRA           [a-zA-Z]

IDENTIFICADOR   {LETRA}({LETRA}|{DIGITO}|"_")*
RESERVADA       ("while"|"for"|"if"|"else"|"do"|"int"|"void"|"float"|"double"|"long"|"than"|"bool"|"char"|"string"|"return"|"break"|"struct"|"type"|"static"|"const"|"def"|"import"|"try"|"catch"|"throw"|"read"|"write")
INTEIRO         {DIGITO}+
REAL            {DIGITO}+"."{DIGITO}+
TEXTO           \"[^\n\"]*\"
CARACTERE       \'({LETRA}|{DIGITO})\'

%%

 /* ---------- comentarios ---------- */
"/*"                      { BEGIN(COMENTARIO_BLOCO); coluna += 2; }
<COMENTARIO_BLOCO>"*/"    { BEGIN(INITIAL); coluna += 2; }
<COMENTARIO_BLOCO>\n      { linha++; coluna = 1; }
<COMENTARIO_BLOCO>.       { coluna++; }
<COMENTARIO_BLOCO><<EOF>> { registrar_erro_lexico("/*", "Comentario nao fechado");
                            BEGIN(INITIAL); yyterminate(); }
"//".*                    { }

 /* ---------- palavras reservadas e identificadores ---------- */
{RESERVADA}     { return entregar(CL_RESERVADA, codigo_reservada(yytext)); }
{IDENTIFICADOR} { return entregar(CL_IDENTIFICADOR, TK_ID); }

 /* ---------- literais ---------- */
{REAL}      { return entregar(CL_REAL, TK_LIT_FLOAT); }
{INTEIRO}   { return entregar(CL_INTEIRO, TK_LIT_INT); }
{TEXTO}     { return entregar(CL_STRING, TK_LIT_STRING); }
{CARACTERE} { return entregar(CL_CHAR, TK_LIT_CHAR); }

 /* ---------- operadores de dois caracteres (reconhecidos antes dos simples) ---------- */
"++"  { return entregar(CL_OP_ARITMETICO, TK_INCR); }
"--"  { return entregar(CL_OP_ARITMETICO, TK_DECR); }
"+="  { return entregar(CL_OP_ATRIBUICAO, TK_ATRIB_SOMA); }
"-="  { return entregar(CL_OP_ATRIBUICAO, TK_ATRIB_SUB); }
"*="  { return entregar(CL_OP_ATRIBUICAO, TK_ATRIB_MULT); }
"/="  { return entregar(CL_OP_ATRIBUICAO, TK_ATRIB_DIV); }
"=="  { return entregar(CL_OP_RELACIONAL, TK_IGUAL); }
"!="  { return entregar(CL_OP_RELACIONAL, TK_DIFERENTE); }
">="  { return entregar(CL_OP_RELACIONAL, TK_MAIOR_IGUAL); }
"<="  { return entregar(CL_OP_RELACIONAL, TK_MENOR_IGUAL); }
"&&"  { return entregar(CL_OP_LOGICO, TK_E); }
"||"  { return entregar(CL_OP_LOGICO, TK_OU); }
"<<"  { return entregar(CL_OP_BITWISE, TK_SHL); }
">>"  { return entregar(CL_OP_BITWISE, TK_SHR); }

 /* ---------- operadores de um caractere ---------- */
"+"   { return entregar(CL_OP_ARITMETICO, '+'); }
"-"   { return entregar(CL_OP_ARITMETICO, '-'); }
"*"   { return entregar(CL_OP_ARITMETICO, '*'); }
"/"   { return entregar(CL_OP_ARITMETICO, '/'); }
"="   { return entregar(CL_OP_ATRIBUICAO, '='); }
">"   { return entregar(CL_OP_RELACIONAL, '>'); }
"<"   { return entregar(CL_OP_RELACIONAL, '<'); }
"!"   { return entregar(CL_OP_LOGICO, '!'); }
"&"   { return entregar(CL_OP_BITWISE, '&'); }
"|"   { return entregar(CL_OP_BITWISE, '|'); }
"^"   { return entregar(CL_OP_BITWISE, '^'); }
"~"   { return entregar(CL_OP_BITWISE, '~'); }

 /* ---------- agrupadores e pontuacao ---------- */
"("   { return entregar(CL_PARENTESES, '('); }
")"   { return entregar(CL_PARENTESES, ')'); }
"{"   { return entregar(CL_CHAVES, '{'); }
"}"   { return entregar(CL_CHAVES, '}'); }
"["   { return entregar(CL_COLCHETES, '['); }
"]"   { return entregar(CL_COLCHETES, ']'); }
";"   { return entregar(CL_PONTUACAO, ';'); }
","   { return entregar(CL_PONTUACAO, ','); }
"."   { return entregar(CL_PONTUACAO, '.'); }
":"   { return entregar(CL_PONTUACAO, ':'); }

 /* ---------- erros lexicos: o lexema e catalogado e a varredura continua ---------- */
{DIGITO}+({LETRA}|"_")({LETRA}|{DIGITO}|"_")* {
    registrar_erro_lexico(yytext, "Identificador malformado");
    coluna += yyleng;
}

\"[^\"\n]*\n {
    yytext[yyleng - 1] = '\0';
    registrar_erro_lexico(yytext, "String nao fechada");
    linha++; coluna = 1;
}

{DIGITO}+"." {
    registrar_erro_lexico(yytext, "Float sem casas decimais");
    coluna += yyleng;
}

 /* ---------- espacos, quebras de linha e caracteres invalidos ---------- */
[ \t\r]+ { coluna += yyleng; }
\n       { linha++; coluna = 1; }
.        { registrar_erro_lexico(yytext, "Caractere invalido"); coluna += yyleng; }

%%

int yywrap(void) {
    return 1;
}

/* ---------- interface usada pelo programa principal ---------- */

void lexico_varrer_arquivo(FILE *fonte) {
    fase_tabelas = 1;
    linha  = 1;
    coluna = 1;

    yyin = fonte;
    yyrestart(fonte);
    BEGIN(INITIAL);
    while (yylex() != 0) {
        /* a varredura completa so alimenta as Tabelas 1 e 3 */
    }
}

void lexico_preparar_parsing(FILE *fonte) {
    fase_tabelas = 0;
    linha       = 1;
    coluna      = 1;
    linha_token = 1;

    rewind(fonte);
    yyin = fonte;
    yyrestart(fonte);
    BEGIN(INITIAL);
}

void lexico_imprimir_tabela_tokens(FILE *saida) {
    TokenNode *atual = inicio_token;
    if (!saida) return;

    fprintf(saida, "%-25s | %-20s | %-6s | %-6s\n", "Lexema", "Token", "Linha", "Coluna");
    fprintf(saida, "--------------------------+----------------------+--------+--------\n");
    while (atual != NULL) {
        fprintf(saida, "%-25s | %-20s | %-6d | %-6d\n",
                atual->lexema, atual->classe, atual->linha, atual->coluna);
        atual = atual->prox;
    }
    if (inicio_token == NULL) {
        fprintf(saida, "(nenhum token valido encontrado)\n");
    }
}

void lexico_imprimir_tabela_erros(FILE *saida) {
    ErroLexNode *atual = inicio_erro;
    if (!saida) return;

    fprintf(saida, "%-20s | %-28s | %-6s | %-6s\n", "Lexema", "Motivo", "Linha", "Coluna");
    fprintf(saida, "---------------------+------------------------------+--------+--------\n");
    while (atual != NULL) {
        fprintf(saida, "%-20s | %-28s | %-6d | %-6d\n",
                atual->lexema, atual->motivo, atual->linha, atual->coluna);
        atual = atual->prox;
    }
    if (inicio_erro == NULL) {
        fprintf(saida, "(nenhum erro lexico encontrado)\n");
    }
}

void lexico_listar_erros(FILE *saida) {
    ErroLexNode *atual = inicio_erro;
    if (!saida) return;
    while (atual != NULL) {
        fprintf(saida, "Erro lexico [%s] (L:%d, C:%d): '%s'\n",
                atual->motivo, atual->linha, atual->coluna, atual->lexema);
        atual = atual->prox;
    }
}

int lexico_quantidade_erros(void) {
    int n = 0;
    ErroLexNode *atual = inicio_erro;
    while (atual != NULL) { n++; atual = atual->prox; }
    return n;
}
