#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "tabela_simbolos.h"
#include "semantica.h"

#define MAX_ERROS_SINTATICOS 200

static Token *toks = NULL;
static int n_toks = 0;
static int pos = 0;
static Token token_eof;

static char erros[MAX_ERROS_SINTATICOS][160];
static int n_erros = 0;

/* Contexto da funcao sendo analisada: materializa o atributo herdado
 * "tipo_retorno_esperado" consumido pela regra comando_retorno. */
static char funcao_atual_nome[MAX_LEXEMA] = "";
static char funcao_atual_tipo[20] = "";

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

/* ---------- acoes semanticas reutilizadas por varias regras ---------- */

/* Verifica a regra "declarar antes de usar" e devolve o tipo do identificador.
 * Retorna "indefinido" quando o identificador nao esta na tabela de simbolos. */
static const char* usar_identificador(const char *nome, int linha) {
    Simbolo *s = tabela_simbolos_buscar(nome);

    if (!s) {
        semantica_erro(linha, "Variavel nao declarada",
                       "identificador '%s' usado sem declaracao previa", nome);
        return "indefinido";
    }

    tabela_simbolos_registrar_uso(nome);
    return s->tipo;
}

/* Aplica o atributo herdado "tipo_esperado" sobre o atributo sintetizado "tipo"
 * da expressao, reportando incompatibilidade de tipos na atribuicao. */
static void verificar_atribuicao(const char *tipo_esperado, const char *tipo_obtido,
                                 const char *destino, int linha) {
    if (!semantica_tipos_compativeis(tipo_esperado, tipo_obtido)) {
        semantica_erro(linha, "Tipo incompativel em atribuicao",
                       "nao e possivel atribuir valor do tipo '%s' a '%s', do tipo '%s'",
                       tipo_obtido, destino, tipo_esperado);
    }
}

/* ---------- prototipos das regras gramaticais ---------- */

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
    funcao_atual_nome[0] = '\0';
    funcao_atual_tipo[0] = '\0';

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

/* ---------- 3. declaracao_funcao ::= ["def"] tipo identificador "(" [lista_parametros] ")" bloco ----------
 * Acao semantica: declara a funcao na tabela de simbolos (categoria = funcao, tipo = tipo de
 * retorno) e define o atributo herdado usado por comando_retorno e por parametro. */
static NoAST* r_declaracao_funcao(void) {
    NoAST *no = no_criar("DECLARACAO_FUNCAO");
    NoAST *tipo_no;
    char nome_func[MAX_LEXEMA] = "";
    int linha_func;

    if (lexema_eh("def")) {
        no_add_filho(no, consumir("def"));
    }

    tipo_no = r_tipo();
    no_add_filho(no, tipo_no);

    linha_func = atual()->linha;
    if (tipo_eh(TK_IDENTIFICADOR)) {
        strncpy(nome_func, atual()->lexema, sizeof(nome_func) - 1);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        erro_sintatico("nome da funcao (identificador)");
    }

    if (nome_func[0]) {
        if (!tabela_simbolos_declarar_funcao(nome_func, tipo_no->rotulo, linha_func)) {
            Simbolo *existente = tabela_simbolos_buscar(nome_func);
            semantica_erro(linha_func, "Redeclaracao de funcao",
                           "'%s' ja foi declarado na linha %d",
                           nome_func, existente ? existente->linha_decl : 0);
        }
    }

    /* atributo herdado: tipo de retorno esperado dentro do corpo desta funcao */
    strncpy(funcao_atual_nome, nome_func, sizeof(funcao_atual_nome) - 1);
    funcao_atual_nome[sizeof(funcao_atual_nome) - 1] = '\0';
    strncpy(funcao_atual_tipo, tipo_no->rotulo, sizeof(funcao_atual_tipo) - 1);
    funcao_atual_tipo[sizeof(funcao_atual_tipo) - 1] = '\0';

    no_add_filho(no, consumir("("));
    if (!lexema_eh(")")) {
        no_add_filho(no, r_lista_parametros());
    }
    no_add_filho(no, consumir(")"));

    no_add_filho(no, r_bloco());

    funcao_atual_nome[0] = '\0';
    funcao_atual_tipo[0] = '\0';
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

/* ---------- 5. parametro ::= tipo identificador ----------
 * Acao semantica: declara o parametro como variavel e acrescenta seu tipo a
 * assinatura da funcao atual (usada depois para conferir as chamadas). */
static NoAST* r_parametro(void) {
    NoAST *no = no_criar("PARAMETRO");
    NoAST *tipo_no = r_tipo();
    no_add_filho(no, tipo_no);

    if (tipo_eh(TK_IDENTIFICADOR)) {
        char nome_param[MAX_LEXEMA];
        int linha_param = atual()->linha;

        strncpy(nome_param, atual()->lexema, sizeof(nome_param) - 1);
        nome_param[sizeof(nome_param) - 1] = '\0';
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();

        if (!tabela_simbolos_declarar_variavel(nome_param, tipo_no->rotulo, linha_param)) {
            Simbolo *existente = tabela_simbolos_buscar(nome_param);
            semantica_erro(linha_param, "Redeclaracao de variavel",
                           "parametro '%s' ja foi declarado na linha %d",
                           nome_param, existente ? existente->linha_decl : 0);
        }

        if (funcao_atual_nome[0]) {
            tabela_simbolos_add_parametro(funcao_atual_nome, tipo_no->rotulo);
        }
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

/* ---------- 8. declaracao_variavel ::= tipo identificador ["=" expressao] ";" ----------
 * Acoes semanticas: (a) declara a variavel, detectando redeclaracao; (b) usa o tipo
 * declarado como atributo herdado para conferir o tipo da expressao de inicializacao. */
static NoAST* r_declaracao_variavel(void) {
    NoAST *no = no_criar("DECLARACAO_VARIAVEL");
    NoAST *tipo_no = r_tipo();
    char nome_var[MAX_LEXEMA] = "";
    int linha_var = atual()->linha;

    no_add_filho(no, tipo_no);

    if (tipo_eh(TK_IDENTIFICADOR)) {
        strncpy(nome_var, atual()->lexema, sizeof(nome_var) - 1);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        erro_sintatico("nome da variavel (identificador)");
    }

    if (nome_var[0]) {
        if (!tabela_simbolos_declarar_variavel(nome_var, tipo_no->rotulo, linha_var)) {
            Simbolo *existente = tabela_simbolos_buscar(nome_var);
            semantica_erro(linha_var, "Redeclaracao de variavel",
                           "'%s' ja foi declarado na linha %d",
                           nome_var, existente ? existente->linha_decl : 0);
        }
    }

    if (lexema_eh("=")) {
        NoAST *expr;
        no_add_filho(no, consumir("="));
        expr = r_expressao();
        no_add_filho(no, expr);
        if (nome_var[0]) {
            verificar_atribuicao(tipo_no->rotulo, expr->tipo, nome_var, linha_var);
        }
    }

    no_set_tipo(no, tipo_no->rotulo);
    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 9. tipo ::= "int" | "float" | "double" | "long" | "bool" | "char" | "string" | "void" ----------
 * O rotulo do no e o proprio nome do tipo: e ele que alimenta o atributo "tipo"
 * das regras de declaracao. */
static NoAST* r_tipo(void) {
    NoAST *no;
    if (tipo_eh(TK_RESERVADA) && eh_palavra_tipo(atual()->lexema)) {
        no = no_criar(atual()->lexema);
        no_set_tipo(no, atual()->lexema);
        avancar();
        return no;
    }
    erro_sintatico("um tipo (int, float, double, long, bool, char, string ou void)");
    no = no_criar("indefinido");
    no_set_tipo(no, "indefinido");
    return no;
}

/* ---------- 10/11. atribuicao ::= identificador op_atribuicao expressao ";" ----------
 * Acoes semanticas: verifica se a variavel de destino foi declarada e compara o
 * tipo dela (atributo herdado) com o tipo sintetizado da expressao. */
static NoAST* r_atribuicao(void) {
    NoAST *no = no_criar("ATRIBUICAO");
    NoAST *expr;
    char nome_var[MAX_LEXEMA] = "";
    char tipo_destino[20] = "";
    int linha_var = atual()->linha;

    if (tipo_eh(TK_IDENTIFICADOR)) {
        strncpy(nome_var, atual()->lexema, sizeof(nome_var) - 1);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        strncpy(tipo_destino, usar_identificador(nome_var, linha_var), sizeof(tipo_destino) - 1);
    } else {
        erro_sintatico("identificador");
    }

    if (tipo_eh(TK_OP_ATRIBUICAO)) {
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
    } else {
        erro_sintatico("operador de atribuicao (=, +=, -=, *= ou /=)");
    }

    expr = r_expressao();
    no_add_filho(no, expr);

    if (nome_var[0]) {
        verificar_atribuicao(tipo_destino, expr->tipo, nome_var, linha_var);
    }

    no_set_tipo(no, tipo_destino);
    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 12. comando_incremento ::= identificador ("++" | "--") ";" ----------
 * Acao semantica: o identificador precisa existir e ser de um tipo numerico. */
static NoAST* r_comando_incremento(void) {
    NoAST *no = no_criar("COMANDO_INCREMENTO");
    char nome_var[MAX_LEXEMA];
    char operador[8];
    const char *tipo_var;
    int linha_var = atual()->linha;

    strncpy(nome_var, atual()->lexema, sizeof(nome_var) - 1);
    nome_var[sizeof(nome_var) - 1] = '\0';
    no_add_filho(no, no_criar(atual()->lexema));
    avancar();

    strncpy(operador, atual()->lexema, sizeof(operador) - 1);
    operador[sizeof(operador) - 1] = '\0';
    no_add_filho(no, no_criar(atual()->lexema));
    avancar();

    tipo_var = usar_identificador(nome_var, linha_var);
    /* reaproveita a regra aritmetica: "x++" equivale a "x + 1" */
    no_set_tipo(no, semantica_tipo_operacao("aritmetica", tipo_var, operador, "int", linha_var));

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
        char nome_var[MAX_LEXEMA];
        int linha_var = atual()->linha;

        strncpy(nome_var, atual()->lexema, sizeof(nome_var) - 1);
        nome_var[sizeof(nome_var) - 1] = '\0';
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();

        usar_identificador(nome_var, linha_var);
    } else {
        NoAST *attr = no_criar("ATRIBUICAO");
        NoAST *expr;
        char nome_var[MAX_LEXEMA] = "";
        char tipo_destino[20] = "";
        int linha_var = atual()->linha;

        if (tipo_eh(TK_IDENTIFICADOR)) {
            strncpy(nome_var, atual()->lexema, sizeof(nome_var) - 1);
            no_add_filho(attr, no_criar(atual()->lexema));
            avancar();
            strncpy(tipo_destino, usar_identificador(nome_var, linha_var), sizeof(tipo_destino) - 1);
        } else {
            erro_sintatico("identificador");
        }
        if (tipo_eh(TK_OP_ATRIBUICAO)) {
            no_add_filho(attr, no_criar(atual()->lexema));
            avancar();
        } else {
            erro_sintatico("operador de atribuicao");
        }
        expr = r_expressao();
        no_add_filho(attr, expr);
        if (nome_var[0]) {
            verificar_atribuicao(tipo_destino, expr->tipo, nome_var, linha_var);
        }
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

/* ---------- 18. comando_leitura ::= "read" "(" identificador ")" ";" ----------
 * Acao semantica: a variavel que recebe o dado lido precisa estar declarada. */
static NoAST* r_comando_leitura(void) {
    NoAST *no = no_criar("COMANDO_LEITURA");
    no_add_filho(no, consumir("read"));
    no_add_filho(no, consumir("("));

    if (tipo_eh(TK_IDENTIFICADOR)) {
        char nome_var[MAX_LEXEMA];
        int linha_var = atual()->linha;

        strncpy(nome_var, atual()->lexema, sizeof(nome_var) - 1);
        nome_var[sizeof(nome_var) - 1] = '\0';
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();

        no_set_tipo(no, usar_identificador(nome_var, linha_var));
    } else {
        erro_sintatico("identificador");
    }

    no_add_filho(no, consumir(")"));
    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 19. comando_escrita ::= "write" "(" expressao ")" ";" ---------- */
static NoAST* r_comando_escrita(void) {
    NoAST *no = no_criar("COMANDO_ESCRITA");
    NoAST *expr;

    no_add_filho(no, consumir("write"));
    no_add_filho(no, consumir("("));
    expr = r_expressao();
    no_add_filho(no, expr);
    no_set_tipo(no, expr->tipo);
    no_add_filho(no, consumir(")"));
    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 20. comando_retorno ::= "return" [expressao] ";" ----------
 * Acao semantica: compara o tipo sintetizado da expressao com o atributo herdado
 * "tipo de retorno da funcao atual". */
static NoAST* r_comando_retorno(void) {
    NoAST *no = no_criar("COMANDO_RETORNO");
    int linha_ret = atual()->linha;

    no_add_filho(no, consumir("return"));

    if (!lexema_eh(";")) {
        NoAST *expr = r_expressao();
        no_add_filho(no, expr);
        no_set_tipo(no, expr->tipo);

        if (funcao_atual_nome[0]) {
            if (strcmp(funcao_atual_tipo, "void") == 0) {
                semantica_erro(linha_ret, "Tipo de retorno incompativel",
                               "funcao '%s' e do tipo void e nao pode retornar um valor",
                               funcao_atual_nome);
            } else if (!semantica_tipos_compativeis(funcao_atual_tipo, expr->tipo)) {
                semantica_erro(linha_ret, "Tipo de retorno incompativel",
                               "funcao '%s' deve retornar '%s', mas a expressao e do tipo '%s'",
                               funcao_atual_nome, funcao_atual_tipo, expr->tipo);
            }
        }
    } else {
        no_set_tipo(no, "void");
        if (funcao_atual_nome[0] && funcao_atual_tipo[0] &&
            strcmp(funcao_atual_tipo, "void") != 0 &&
            strcmp(funcao_atual_tipo, "indefinido") != 0) {
            semantica_erro(linha_ret, "Tipo de retorno incompativel",
                           "funcao '%s' deve retornar um valor do tipo '%s'",
                           funcao_atual_nome, funcao_atual_tipo);
        }
    }

    no_add_filho(no, consumir(";"));
    return no;
}

/* ---------- 21/22. chamada_funcao ::= identificador "(" [expressao {"," expressao}] ")" ----------
 * Acoes semanticas: a funcao precisa estar declarada, a quantidade de argumentos deve
 * bater com a assinatura e cada argumento deve ser compativel com o parametro
 * correspondente. O tipo sintetizado da chamada e o tipo de retorno da funcao. */
static NoAST* r_chamada_funcao(void) {
    NoAST *no = no_criar("CHAMADA_FUNCAO");
    NoAST *argumentos[MAX_FILHOS];
    Simbolo *f;
    char nome_func[MAX_LEXEMA];
    int n_args = 0;
    int linha_chamada = atual()->linha;

    strncpy(nome_func, atual()->lexema, sizeof(nome_func) - 1);
    nome_func[sizeof(nome_func) - 1] = '\0';
    no_add_filho(no, no_criar(atual()->lexema));
    avancar();

    no_add_filho(no, consumir("("));

    if (!lexema_eh(")")) {
        NoAST *args = no_criar("LISTA_ARGUMENTOS");
        NoAST *arg = r_expressao();

        no_add_filho(args, arg);
        argumentos[n_args++] = arg;

        while (lexema_eh(",")) {
            no_add_filho(args, consumir(","));
            arg = r_expressao();
            no_add_filho(args, arg);
            if (n_args < MAX_FILHOS) argumentos[n_args++] = arg;
        }
        no_add_filho(no, args);
    }

    no_add_filho(no, consumir(")"));

    f = tabela_simbolos_buscar(nome_func);
    if (!f) {
        semantica_erro(linha_chamada, "Funcao nao declarada",
                       "funcao '%s' nao foi declarada", nome_func);
        no_set_tipo(no, "indefinido");
    } else if (f->categoria != CAT_FUNCAO) {
        semantica_erro(linha_chamada, "Identificador nao e funcao",
                       "'%s' foi declarado como variavel do tipo '%s' e nao pode ser chamado",
                       nome_func, f->tipo);
        no_set_tipo(no, "indefinido");
    } else {
        tabela_simbolos_registrar_uso(nome_func);

        if (f->n_parametros != n_args) {
            semantica_erro(linha_chamada, "Numero de argumentos incompativel",
                           "funcao '%s' espera %d argumento(s), mas recebeu %d",
                           nome_func, f->n_parametros, n_args);
        } else {
            int i;
            for (i = 0; i < n_args; i++) {
                if (!semantica_tipos_compativeis(f->tipos_parametros[i], argumentos[i]->tipo)) {
                    semantica_erro(linha_chamada, "Tipo de argumento incompativel",
                                   "argumento %d de '%s' espera tipo '%s', mas recebeu '%s'",
                                   i + 1, nome_func, f->tipos_parametros[i], argumentos[i]->tipo);
                }
            }
        }

        no_set_tipo(no, f->tipo);
    }

    return no;
}

/* ---------- 23. expressao ::= expressao_logica ---------- */
static NoAST* r_expressao(void) {
    return r_expressao_logica();
}

/* ---------- 24. expressao_logica ::= expressao_bitwise { ("&&"|"||") expressao_bitwise } ---------- */
static NoAST* r_expressao_logica(void) {
    NoAST *esq = r_expressao_bitwise();

    while (lexema_eh("&&") || lexema_eh("||")) {
        NoAST *no = no_criar("EXPRESSAO_LOGICA");
        NoAST *dir;
        char operador[8];
        int linha_op = atual()->linha;

        strncpy(operador, atual()->lexema, sizeof(operador) - 1);
        operador[sizeof(operador) - 1] = '\0';

        no_add_filho(no, esq);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        dir = r_expressao_bitwise();
        no_add_filho(no, dir);

        no_set_tipo(no, semantica_tipo_operacao("logica", esq->tipo, operador, dir->tipo, linha_op));
        esq = no;
    }

    return esq;
}

/* ---------- 25. expressao_bitwise ::= expressao_relacional { ("&"|"|"|"^"|"<<"|">>") expressao_relacional } ---------- */
static NoAST* r_expressao_bitwise(void) {
    NoAST *esq = r_expressao_relacional();

    while (tipo_eh(TK_OP_BITWISE)) {
        NoAST *no = no_criar("EXPRESSAO_BITWISE");
        NoAST *dir;
        char operador[8];
        int linha_op = atual()->linha;

        strncpy(operador, atual()->lexema, sizeof(operador) - 1);
        operador[sizeof(operador) - 1] = '\0';

        no_add_filho(no, esq);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        dir = r_expressao_relacional();
        no_add_filho(no, dir);

        no_set_tipo(no, semantica_tipo_operacao("bitwise", esq->tipo, operador, dir->tipo, linha_op));
        esq = no;
    }

    return esq;
}

/* ---------- 26. expressao_relacional ::= expressao_aritmetica [ (op_rel) expressao_aritmetica ] ---------- */
static NoAST* r_expressao_relacional(void) {
    NoAST *esq = r_expressao_aritmetica();

    if (tipo_eh(TK_OP_RELACIONAL)) {
        NoAST *no = no_criar("EXPRESSAO_RELACIONAL");
        NoAST *dir;
        char operador[8];
        int linha_op = atual()->linha;

        strncpy(operador, atual()->lexema, sizeof(operador) - 1);
        operador[sizeof(operador) - 1] = '\0';

        no_add_filho(no, esq);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        dir = r_expressao_aritmetica();
        no_add_filho(no, dir);

        no_set_tipo(no, semantica_tipo_operacao("relacional", esq->tipo, operador, dir->tipo, linha_op));
        return no;
    }

    return esq;
}

/* ---------- 27. expressao_aritmetica ::= termo { ("+"|"-") termo } ---------- */
static NoAST* r_expressao_aritmetica(void) {
    NoAST *esq = r_termo();

    while (lexema_eh("+") || lexema_eh("-")) {
        NoAST *no = no_criar("EXPRESSAO_ARITMETICA");
        NoAST *dir;
        char operador[8];
        int linha_op = atual()->linha;

        strncpy(operador, atual()->lexema, sizeof(operador) - 1);
        operador[sizeof(operador) - 1] = '\0';

        no_add_filho(no, esq);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        dir = r_termo();
        no_add_filho(no, dir);

        no_set_tipo(no, semantica_tipo_operacao("aritmetica", esq->tipo, operador, dir->tipo, linha_op));
        esq = no;
    }

    return esq;
}

/* ---------- 28. termo ::= fator { ("*"|"/") fator } ---------- */
static NoAST* r_termo(void) {
    NoAST *esq = r_fator();

    while (lexema_eh("*") || lexema_eh("/")) {
        NoAST *no = no_criar("TERMO");
        NoAST *dir;
        char operador[8];
        int linha_op = atual()->linha;

        strncpy(operador, atual()->lexema, sizeof(operador) - 1);
        operador[sizeof(operador) - 1] = '\0';

        no_add_filho(no, esq);
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        dir = r_fator();
        no_add_filho(no, dir);

        no_set_tipo(no, semantica_tipo_operacao("aritmetica", esq->tipo, operador, dir->tipo, linha_op));
        esq = no;
    }

    return esq;
}

/* ---------- 29/30. fator ::= identificador | chamada_funcao | numero | string | char
 *                            | "(" expressao ")" | ("!"|"-"|"~") fator ----------
 * E aqui que o atributo sintetizado "tipo" nasce: literais recebem o tipo da sua
 * classe lexica e identificadores recebem o tipo guardado na tabela de simbolos. */
static NoAST* r_fator(void) {
    NoAST *no;

    if (tipo_eh(TK_IDENTIFICADOR)) {
        char nome_var[MAX_LEXEMA];
        int linha_uso = atual()->linha;

        if (strcmp(proximo()->lexema, "(") == 0) {
            return r_chamada_funcao();
        }

        strncpy(nome_var, atual()->lexema, sizeof(nome_var) - 1);
        nome_var[sizeof(nome_var) - 1] = '\0';
        no = no_criar(atual()->lexema);
        avancar();

        no_set_tipo(no, usar_identificador(nome_var, linha_uso));
        return no;
    }

    if (tipo_eh(TK_INTEIRO) || tipo_eh(TK_FLOAT) || tipo_eh(TK_STRING) || tipo_eh(TK_CHAR)) {
        TipoToken classe = atual()->tipo;

        no = no_criar(atual()->lexema);
        avancar();

        if (classe == TK_INTEIRO)      no_set_tipo(no, "int");
        else if (classe == TK_FLOAT)   no_set_tipo(no, "float");
        else if (classe == TK_STRING)  no_set_tipo(no, "string");
        else                           no_set_tipo(no, "char");

        return no;
    }

    if (lexema_eh("(")) {
        NoAST *expr;
        no = no_criar("FATOR_PARENTESES");
        no_add_filho(no, consumir("("));
        expr = r_expressao();
        no_add_filho(no, expr);
        no_add_filho(no, consumir(")"));
        no_set_tipo(no, expr->tipo);
        return no;
    }

    if (lexema_eh("!") || lexema_eh("-") || lexema_eh("~")) {
        NoAST *sub;
        char operador = atual()->lexema[0];

        no = no_criar("FATOR_UNARIO");
        no_add_filho(no, no_criar(atual()->lexema));
        avancar();
        sub = r_fator();
        no_add_filho(no, sub);

        /* "!" sempre produz um valor logico; "-" e "~" preservam o tipo do operando */
        no_set_tipo(no, (operador == '!') ? "bool" : sub->tipo);
        return no;
    }

    erro_sintatico("um valor (identificador, numero, string, char ou '(')");
    no = no_criar("ERRO_FATOR");
    no_set_tipo(no, "indefinido");
    if (!tipo_eh(TK_EOF)) avancar();
    return no;
}
