#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

#define MAX_ERROS_SINTATICOS 200

static Token *toks = NULL;
static int n_toks = 0;
static int pos = 0;
static Token token_eof;

static char erros[MAX_ERROS_SINTATICOS][160];
static int n_erros = 0;

/* ---------- utilitarios de acesso ao vetor de tokens ---------- */

static Token* atual(void) {
    if (pos < n_toks) return &toks[pos];
    return &token_eof;
}

static Token* proximo(void) {
    if (pos + 1 < n_toks) return &toks[pos + 1];
    return &token_eof;
}

static void avancar(void) {
    if (pos < n_toks) pos++;
}

static int lexema_eh(const char *lex) {
    return strcmp(atual()->lexema, lex) == 0;
}

static int tipo_eh(TipoToken t) {
    return atual()->tipo == t;
}

static int eh_palavra_tipo(const char *lex) {
    static const char *tipos[] = {"int", "float", "double", "long", "bool", "char", "string", "void", NULL};
    int i;
    for (i = 0; tipos[i] != NULL; i++) {
        if (strcmp(lex, tipos[i]) == 0) return 1;
    }
    return 0;
}

static void erro_sintatico(const char *esperado) {
    if (n_erros < MAX_ERROS_SINTATICOS) {
        snprintf(erros[n_erros], sizeof(erros[n_erros]),
                 "Erro sintatico (L:%d, C:%d): esperado %s, encontrado '%s'",
                 atual()->linha, atual()->coluna, esperado,
                 tipo_eh(TK_EOF) ? "fim do arquivo" : atual()->lexema);
        n_erros++;
    }
}

/* Consome o token atual se seu lexema for o esperado; caso contrario registra erro sintatico.
 * Sempre retorna um no (folha), mesmo em erro, para a arvore nao perder a posicao do problema. */
static NoAST* consumir(const char *lexema_esperado) {
    char buf[64];
    NoAST *folha;

    if (lexema_eh(lexema_esperado)) {
        folha = no_criar(atual()->lexema);
        avancar();
        return folha;
    }

    snprintf(buf, sizeof(buf), "'%s'", lexema_esperado);
    erro_sintatico(buf);
    folha = no_criar("(ausente)");
    return folha;
}

/* Modo panico: avanca ate encontrar um ';' (que e consumido, pois encerra o comando) ou um
 * '}' / fim de arquivo (que NAO e consumido, para o bloco que o espera poder finalizar). */
static void sincronizar(void) {
    while (!tipo_eh(TK_EOF) && !lexema_eh(";") && !lexema_eh("}")) {
        avancar();
    }
    if (lexema_eh(";")) {
        avancar();
    }
}

/* ---------- protótipos das regras gramaticais ---------- */

static NoAST* r_programa(void);
static NoAST* r_declaracao_biblioteca(void);
static NoAST* r_declaracao_funcao(void);
static NoAST* r_lista_parametros(void);
static NoAST* r_parametro(void);
static NoAST* r_bloco(void);
static NoAST* r_comando(void);
static NoAST* r_declaracao_variavel(void);
static NoAST* r_tipo(void);
static NoAST* r_atribuicao(void);
static NoAST* r_comando_incremento(void);
static NoAST* r_condicional(void);
static NoAST* r_repeticao(void);
static NoAST* r_laco_while(void);
static NoAST* r_laco_for(void);
static NoAST* r_laco_do_while(void);
static NoAST* r_comando_leitura(void);
static NoAST* r_comando_escrita(void);
static NoAST* r_comando_retorno(void);
static NoAST* r_chamada_funcao(void);
static NoAST* r_expressao(void);
static NoAST* r_expressao_logica(void);
static NoAST* r_expressao_bitwise(void);
static NoAST* r_expressao_relacional(void);
static NoAST* r_expressao_aritmetica(void);
static NoAST* r_termo(void);
static NoAST* r_fator(void);

/* ---------- API publica ---------- */

void parser_iniciar(Token *tokens, int quantidade) {
    toks = tokens;
    n_toks = quantidade;
    pos = 0;
    n_erros = 0;

    strcpy(token_eof.lexema, "$");
    token_eof.tipo = TK_EOF;
    token_eof.linha = (n_toks > 0) ? toks[n_toks - 1].linha : 1;
    token_eof.coluna = (n_toks > 0) ? toks[n_toks - 1].coluna : 1;
}

NoAST* parser_executar(int *quantidade_erros) {
    NoAST *raiz = r_programa();
    if (quantidade_erros) *quantidade_erros = n_erros;
    return raiz;
}

void parser_imprimir_erros(FILE *saida) {
    int i;
    if (!saida) return;
    for (i = 0; i < n_erros; i++) {
        fprintf(saida, "%s\n", erros[i]);
    }
}

/* ---------- 1. programa ::= { declaracao_biblioteca } { declaracao_funcao } ---------- */
static NoAST* r_programa(void) {
    NoAST *raiz = no_criar("PROGRAMA");

    while (lexema_eh("import")) {
        no_add_filho(raiz, r_declaracao_biblioteca());
    }

    while (!tipo_eh(TK_EOF)) {
        no_add_filho(raiz, r_declaracao_funcao());
    }

    return raiz;
}

/* ---------- 2. declaracao_biblioteca ::= "import" identificador ";" ---------- */
static NoAST* r_declaracao_biblioteca(void) {
    NoAST *no = no_criar("DECLARACAO_BIBLIOTECA");
    no_add_filho(no, consumir("import"));

    if (tipo_eh(TK_IDENTIFICADOR) || tipo_eh(TK_STRING)) {
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        erro_sintatico("nome de biblioteca (identificador ou string)");
    }

    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 3. declaracao_funcao ::= ["def"] tipo identificador "(" [lista_parametros] ")" bloco ---------- */
static NoAST* r_declaracao_funcao(void) {
    NoAST *no = no_criar("DECLARACAO_FUNCAO");

    if (lexema_eh("def")) {
        no_add_filho(no, consumir("def"));
    }

    no_add_filho(no, r_tipo());

    if (tipo_eh(TK_IDENTIFICADOR)) {
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        erro_sintatico("nome da funcao (identificador)");
    }

    no_add_filho(no, consumir("("));
    if (!lexema_eh(")")) {
        no_add_filho(no, r_lista_parametros());
    }
    no_add_filho(no, consumir(")"));

    no_add_filho(no, r_bloco());
    return no;
}

/* ---------- 4. lista_parametros ::= parametro { "," parametro } ---------- */
static NoAST* r_lista_parametros(void) {
    NoAST *no = no_criar("LISTA_PARAMETROS");
    no_add_filho(no, r_parametro());
    while (lexema_eh(",")) {
        no_add_filho(no, consumir(","));
        no_add_filho(no, r_parametro());
    }
    return no;
}

/* ---------- 5. parametro ::= tipo identificador ---------- */
static NoAST* r_parametro(void) {
    NoAST *no = no_criar("PARAMETRO");
    no_add_filho(no, r_tipo());
    if (tipo_eh(TK_IDENTIFICADOR)) {
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        erro_sintatico("nome do parametro (identificador)");
    }
    return no;
}

/* ---------- 6. bloco ::= "{" { comando } "}" ---------- */
static NoAST* r_bloco(void) {
    NoAST *no = no_criar("BLOCO");
    no_add_filho(no, consumir("{"));

    while (!lexema_eh("}") && !tipo_eh(TK_EOF)) {
        int pos_antes = pos;
        no_add_filho(no, r_comando());
        if (pos == pos_antes) {
            /* protecao contra loop infinito: nenhum token foi consumido */
            erro_sintatico("comando valido");
            avancar();
        }
    }

    no_add_filho(no, consumir("}"));
    return no;
}

/* ---------- 7. comando ::= varias alternativas (despacho por lookahead) ---------- */
static NoAST* r_comando(void) {
    NoAST *no;

    if (lexema_eh("{")) {
        return r_bloco();
    }
    if (lexema_eh("if")) {
        return r_condicional();
    }
    if (lexema_eh("while") || lexema_eh("for") || lexema_eh("do")) {
        return r_repeticao();
    }
    if (lexema_eh("read")) {
        return r_comando_leitura();
    }
    if (lexema_eh("write")) {
        return r_comando_escrita();
    }
    if (lexema_eh("return")) {
        return r_comando_retorno();
    }
    if (tipo_eh(TK_RESERVADA) && eh_palavra_tipo(atual()->lexema)) {
        return r_declaracao_variavel();
    }
    if (tipo_eh(TK_IDENTIFICADOR)) {
        if (strcmp(proximo()->lexema, "(") == 0) {
            no = no_criar("CHAMADA_COMANDO");
            no_add_filho(no, r_chamada_funcao());
            no_add_filho(no, consumir(";"));
            return no;
        }
        if (strcmp(proximo()->lexema, "++") == 0 || strcmp(proximo()->lexema, "--") == 0) {
            return r_comando_incremento();
        }
        return r_atribuicao();
    }

    erro_sintatico("um comando (declaracao, atribuicao, if, while, for, do, read, write ou return)");
    no = no_criar("ERRO_COMANDO");
    sincronizar();
    return no;
}

/* ---------- 8. declaracao_variavel ::= tipo identificador ["=" expressao] ";" ---------- */
static NoAST* r_declaracao_variavel(void) {
    NoAST *no = no_criar("DECLARACAO_VARIAVEL");
    no_add_filho(no, r_tipo());

    if (tipo_eh(TK_IDENTIFICADOR)) {
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        erro_sintatico("nome da variavel (identificador)");
    }

    if (lexema_eh("=")) {
        no_add_filho(no, consumir("="));
        no_add_filho(no, r_expressao());
    }

    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 9. tipo ::= "int" | "float" | "double" | "long" | "bool" | "char" | "string" | "void" ---------- */
static NoAST* r_tipo(void) {
    NoAST *no;
    if (tipo_eh(TK_RESERVADA) && eh_palavra_tipo(atual()->lexema)) {
        no = no_criar(atual()->lexema);
        avancar();
        return no;
    }
    erro_sintatico("um tipo (int, float, double, long, bool, char, string ou void)");
    return no_criar("(tipo ausente)");
}

/* ---------- 10/11. atribuicao ::= identificador op_atribuicao expressao ";" ---------- */
static NoAST* r_atribuicao(void) {
    NoAST *no = no_criar("ATRIBUICAO");

    if (tipo_eh(TK_IDENTIFICADOR)) {
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        erro_sintatico("identificador");
    }

    if (tipo_eh(TK_OP_ATRIBUICAO)) {
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        erro_sintatico("operador de atribuicao (=, +=, -=, *= ou /=)");
    }

    no_add_filho(no, r_expressao());
    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 12. comando_incremento ::= identificador ("++" | "--") ";" ---------- */
static NoAST* r_comando_incremento(void) {
    NoAST *no = no_criar("COMANDO_INCREMENTO");

    no_add_filho(no, no_criar(atual()->lexema));
    avancar();

    no_add_filho(no, no_criar(atual()->lexema));
    avancar();

    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 13. condicional ::= "if" "(" expressao ")" bloco ["else" bloco] ---------- */
static NoAST* r_condicional(void) {
    NoAST *no = no_criar("CONDICIONAL");
    no_add_filho(no, consumir("if"));
    no_add_filho(no, consumir("("));
    no_add_filho(no, r_expressao());
    no_add_filho(no, consumir(")"));
    no_add_filho(no, r_bloco());

    if (lexema_eh("else")) {
        no_add_filho(no, consumir("else"));
        no_add_filho(no, r_bloco());
    }

    return no;
}

/* ---------- 14. repeticao ::= laco_while | laco_for | laco_do_while ---------- */
static NoAST* r_repeticao(void) {
    if (lexema_eh("while")) return r_laco_while();
    if (lexema_eh("for")) return r_laco_for();
    return r_laco_do_while();
}

/* ---------- 15. laco_while ::= "while" "(" expressao ")" bloco ---------- */
static NoAST* r_laco_while(void) {
    NoAST *no = no_criar("LACO_WHILE");
    no_add_filho(no, consumir("while"));
    no_add_filho(no, consumir("("));
    no_add_filho(no, r_expressao());
    no_add_filho(no, consumir(")"));
    no_add_filho(no, r_bloco());
    return no;
}

/* ---------- 16. laco_for ::= "for" "(" (atribuicao|declaracao_variavel) expressao ";" atribuicao_simples ")" bloco ---------- */
static NoAST* r_laco_for(void) {
    NoAST *no = no_criar("LACO_FOR");
    no_add_filho(no, consumir("for"));
    no_add_filho(no, consumir("("));

    if (tipo_eh(TK_RESERVADA) && eh_palavra_tipo(atual()->lexema)) {
        no_add_filho(no, r_declaracao_variavel());
    } else {
        no_add_filho(no, r_atribuicao());
    }

    no_add_filho(no, r_expressao());
    no_add_filho(no, consumir(";"));

    if (tipo_eh(TK_IDENTIFICADOR) &&
        (strcmp(proximo()->lexema, "++") == 0 || strcmp(proximo()->lexema, "--") == 0)) {
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        NoAST *attr = no_criar("ATRIBUICAO");
        if (tipo_eh(TK_IDENTIFICADOR)) {
            no_add_filho(attr, no_criar(atual()->lexema));
            avancar();
        } else {
            erro_sintatico("identificador");
        }
        if (tipo_eh(TK_OP_ATRIBUICAO)) {
            no_add_filho(attr, no_criar(atual()->lexema));
            avancar();
        } else {
            erro_sintatico("operador de atribuicao");
        }
        no_add_filho(attr, r_expressao());
        no_add_filho(no, attr);
    }

    no_add_filho(no, consumir(")"));
    no_add_filho(no, r_bloco());
    return no;
}

/* ---------- 17. laco_do_while ::= "do" bloco "while" "(" expressao ")" ";" ---------- */
static NoAST* r_laco_do_while(void) {
    NoAST *no = no_criar("LACO_DO_WHILE");
    no_add_filho(no, consumir("do"));
    no_add_filho(no, r_bloco());
    no_add_filho(no, consumir("while"));
    no_add_filho(no, consumir("("));
    no_add_filho(no, r_expressao());
    no_add_filho(no, consumir(")"));
    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 18/19. comando_leitura ::= "read" "(" identificador ")" ";" ---------- */
static NoAST* r_comando_leitura(void) {
    NoAST *no = no_criar("COMANDO_LEITURA");
    no_add_filho(no, consumir("read"));
    no_add_filho(no, consumir("("));

    if (tipo_eh(TK_IDENTIFICADOR)) {
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        erro_sintatico("identificador");
    }

    no_add_filho(no, consumir(")"));
    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 20. comando_escrita ::= "write" "(" expressao ")" ";" ---------- */
static NoAST* r_comando_escrita(void) {
    NoAST *no = no_criar("COMANDO_ESCRITA");
    no_add_filho(no, consumir("write"));
    no_add_filho(no, consumir("("));
    no_add_filho(no, r_expressao());
    no_add_filho(no, consumir(")"));
    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 21. comando_retorno ::= "return" [expressao] ";" ---------- */
static NoAST* r_comando_retorno(void) {
    NoAST *no = no_criar("COMANDO_RETORNO");
    no_add_filho(no, consumir("return"));

    if (!lexema_eh(";")) {
        no_add_filho(no, r_expressao());
    }

    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 22/23. chamada_funcao ::= identificador "(" [expressao {"," expressao}] ")" ---------- */
static NoAST* r_chamada_funcao(void) {
    NoAST *no = no_criar("CHAMADA_FUNCAO");

    no_add_filho(no, no_criar(atual()->lexema));
    avancar();

    no_add_filho(no, consumir("("));

    if (!lexema_eh(")")) {
        NoAST *args = no_criar("LISTA_ARGUMENTOS");
        no_add_filho(args, r_expressao());
        while (lexema_eh(",")) {
            no_add_filho(args, consumir(","));
            no_add_filho(args, r_expressao());
        }
        no_add_filho(no, args);
    }

    no_add_filho(no, consumir(")"));
    return no;
}

/* ---------- 24. expressao ::= expressao_logica ---------- */
static NoAST* r_expressao(void) {
    return r_expressao_logica();
}

/* ---------- 25. expressao_logica ::= expressao_bitwise { ("&&"|"||") expressao_bitwise } ---------- */
static NoAST* r_expressao_logica(void) {
    NoAST *esq = r_expressao_bitwise();
    while (lexema_eh("&&") || lexema_eh("||")) {
        NoAST *no = no_criar("EXPRESSAO_LOGICA");
        no_add_filho(no, esq);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        no_add_filho(no, r_expressao_bitwise());
        esq = no;
    }
    return esq;
}

/* ---------- 26. expressao_bitwise ::= expressao_relacional { ("&"|"|"|"^"|"<<"|">>") expressao_relacional } ---------- */
static NoAST* r_expressao_bitwise(void) {
    NoAST *esq = r_expressao_relacional();
    while (tipo_eh(TK_OP_BITWISE)) {
        NoAST *no = no_criar("EXPRESSAO_BITWISE");
        no_add_filho(no, esq);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        no_add_filho(no, r_expressao_relacional());
        esq = no;
    }
    return esq;
}

/* ---------- 27. expressao_relacional ::= expressao_aritmetica [ (op_rel) expressao_aritmetica ] ---------- */
static NoAST* r_expressao_relacional(void) {
    NoAST *esq = r_expressao_aritmetica();
    if (tipo_eh(TK_OP_RELACIONAL)) {
        NoAST *no = no_criar("EXPRESSAO_RELACIONAL");
        no_add_filho(no, esq);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        no_add_filho(no, r_expressao_aritmetica());
        return no;
    }
    return esq;
}

/* ---------- 28. expressao_aritmetica ::= termo { ("+"|"-") termo } ---------- */
static NoAST* r_expressao_aritmetica(void) {
    NoAST *esq = r_termo();
    while (lexema_eh("+") || lexema_eh("-")) {
        NoAST *no = no_criar("EXPRESSAO_ARITMETICA");
        no_add_filho(no, esq);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        no_add_filho(no, r_termo());
        esq = no;
    }
    return esq;
}

/* ---------- 29. termo ::= fator { ("*"|"/") fator } ---------- */
static NoAST* r_termo(void) {
    NoAST *esq = r_fator();
    while (lexema_eh("*") || lexema_eh("/")) {
        NoAST *no = no_criar("TERMO");
        no_add_filho(no, esq);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        no_add_filho(no, r_fator());
        esq = no;
    }
    return esq;
}

/* ---------- 30. fator ::= identificador | chamada_funcao | numero | string | char
 *                         | "(" expressao ")" | ("!"|"-"|"~") fator ---------- */
static NoAST* r_fator(void) {
    NoAST *no;

    if (tipo_eh(TK_IDENTIFICADOR)) {
        if (strcmp(proximo()->lexema, "(") == 0) {
            return r_chamada_funcao();
        }
        no = no_criar(atual()->lexema);
        avancar();
        return no;
    }

    if (tipo_eh(TK_INTEIRO) || tipo_eh(TK_FLOAT) || tipo_eh(TK_STRING) || tipo_eh(TK_CHAR)) {
        no = no_criar(atual()->lexema);
        avancar();
        return no;
    }

    if (lexema_eh("(")) {
        no = no_criar("FATOR_PARENTESES");
        no_add_filho(no, consumir("("));
        no_add_filho(no, r_expressao());
        no_add_filho(no, consumir(")"));
        return no;
    }

    if (lexema_eh("!") || lexema_eh("-") || lexema_eh("~")) {
        no = no_criar("FATOR_UNARIO");
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        no_add_filho(no, r_fator());
        return no;
    }

    erro_sintatico("um valor (identificador, numero, string, char ou '(')");
    no = no_criar("ERRO_FATOR");
    if (!tipo_eh(TK_EOF)) avancar();
    return no;
}
