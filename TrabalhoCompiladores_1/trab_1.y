/* ==========================================================================
 * trab_1.y - Analisador sintatico (yacc/bison) da linguagem Pakao
 *
 * A gramatica abaixo e uma GRAMATICA DE ATRIBUTOS: cada producao tem uma acao
 * semantica que calcula os atributos da construcao reconhecida.
 *
 *   Atributos SINTETIZADOS (sobem na arvore, campos de NoAST):
 *      tipo          - tipo da expressao/declaracao;
 *      eh_constante  - a subarvore e uma constante conhecida em compilacao;
 *      valor         - valor dessa constante;
 *      n_filhos      - usado em lista_argumentos como "numero de argumentos".
 *
 *   Atributos HERDADOS (descem na arvore, variaveis de contexto deste arquivo):
 *      funcao_atual        - funcao que esta sendo analisada;
 *      tipo_retorno_atual  - tipo de retorno exigido dentro dela;
 *      escopo atual        - mantido pela tabela de simbolos;
 *      profundidade_laco   - quantos lacos envolvem o comando atual.
 * ========================================================================== */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "token.h"
#include "lexico.h"
#include "arvore.h"
#include "tabela_simbolos.h"
#include "semantica.h"
#include "sintatico.h"

#define MAX_ERROS_SINTATICOS 200

int  yylex(void);
void yyerror(const char *mensagem);

static NoAST *raiz_arvore = NULL;

static char erros_sintaticos[MAX_ERROS_SINTATICOS][220];
static int  n_erros_sintaticos = 0;

/* ---------- atributos herdados: contexto da funcao e dos lacos ---------- */
static char funcao_atual[MAX_NOME]   = "";
static char tipo_retorno_atual[20]   = "";
static int  funcao_tem_retorno       = 0;
static int  profundidade_laco        = 0;

/* ---------- utilitarios de construcao da arvore ---------- */

/* Folha criada a partir dos atributos lexicos de um terminal */
static NoAST* folha(InfoToken t) {
    return no_criar(t.lexema, t.linha);
}

/* No de regra cujo rotulo mostra o detalhe relevante, ex.: "ATRIBUICAO (+=)" */
static NoAST* no_rotulado(const char *base, const char *detalhe, int linha) {
    char rotulo[160];
    snprintf(rotulo, sizeof(rotulo), "%s (%s)", base, detalhe);
    return no_criar(rotulo, linha);
}

/* ---------- acoes semanticas reutilizadas por varias producoes ---------- */

/*
 * Regra "declarar antes de usar": devolve o tipo do identificador e contabiliza
 * o uso. Tambem verifica se a variavel ja recebeu algum valor.
 */
static const char* usar_identificador(const char *nome, int linha) {
    Simbolo *s = tabela_simbolos_buscar(nome);

    if (!s) {
        semantica_erro(linha, "Variavel nao declarada",
                       "identificador '%s' usado sem declaracao previa", nome);
        return "indefinido";
    }
    if (s->categoria == CAT_FUNCAO) {
        semantica_erro(linha, "Uso indevido de funcao",
                       "'%s' e uma funcao e precisa ser chamada com '()'", nome);
        return "indefinido";
    }
    if (!s->inicializada && !s->avisado) {
        semantica_erro(linha, "Variavel nao inicializada",
                       "'%s' e lido antes de receber um valor", nome);
        s->avisado = 1;   /* evita repetir o mesmo erro a cada uso */
    }

    s->ocorrencias++;
    return s->tipo;
}

/* Aplica o atributo herdado "tipo do destino" sobre o tipo sintetizado da expressao */
static void verificar_atribuicao(const char *tipo_destino, const char *tipo_origem,
                                 const char *destino, int linha) {
    if (!semantica_tipos_compativeis(tipo_destino, tipo_origem)) {
        semantica_erro(linha, "Tipo incompativel em atribuicao",
                       "nao e possivel atribuir valor do tipo '%s' a '%s', do tipo '%s'",
                       tipo_origem, destino, tipo_destino);
    }
}

/* A expressao de controle de if/while/for/do precisa ser numerica ou logica */
static void verificar_condicao(NoAST *expressao, const char *construcao) {
    if (!expressao) return;
    if (!semantica_tipo_eh_condicao(expressao->tipo)) {
        semantica_erro(expressao->linha, "Condicao invalida",
                       "a condicao do '%s' e do tipo '%s' e nao pode ser avaliada como logica",
                       construcao, expressao->tipo);
    }
}

/* Dobra constantes: permite detectar divisao por zero mesmo em "10 / (5 - 5)" */
static double calcular_constante(double a, const char *operador, double b) {
    if (strcmp(operador, "+") == 0) return a + b;
    if (strcmp(operador, "-") == 0) return a - b;
    if (strcmp(operador, "*") == 0) return a * b;
    if (strcmp(operador, "/") == 0) return (b == 0.0) ? 0.0 : a / b;
    return 0.0;
}

/*
 * Monta o no de uma operacao binaria e calcula seus atributos sintetizados:
 * o tipo (pela regra de tipos da categoria) e, quando possivel, o valor constante.
 */
static NoAST* operacao_binaria(const char *base, const char *categoria,
                               NoAST *esquerda, InfoToken operador, NoAST *direita) {
    NoAST *no = no_rotulado(base, operador.lexema, operador.linha);

    no_add_filho(no, esquerda);
    no_add_filho(no, direita);
    no_set_tipo(no, semantica_tipo_operacao(categoria, esquerda->tipo, operador.lexema,
                                            direita->tipo, operador.linha));

    if (strcmp(operador.lexema, "/") == 0 && direita->eh_constante && direita->valor == 0.0) {
        semantica_erro(operador.linha, "Divisao por zero",
                       "o divisor da expressao e a constante zero");
    }
    if (strcmp(categoria, "aritmetica") == 0 && esquerda->eh_constante && direita->eh_constante) {
        no_set_constante(no, calcular_constante(esquerda->valor, operador.lexema, direita->valor));
    }
    return no;
}

/* Encerra a analise de uma funcao: confere o return obrigatorio e fecha o escopo */
static void finalizar_funcao(int linha) {
    if (funcao_atual[0] && tipo_retorno_atual[0] &&
        strcmp(tipo_retorno_atual, "void") != 0 &&
        strcmp(tipo_retorno_atual, "indefinido") != 0 && !funcao_tem_retorno) {
        semantica_erro(linha, "Funcao sem retorno",
                       "funcao '%s' e do tipo '%s' mas nao possui comando return",
                       funcao_atual, tipo_retorno_atual);
    }
    tabela_simbolos_fechar_escopo();
    funcao_atual[0] = '\0';
    tipo_retorno_atual[0] = '\0';
    funcao_tem_retorno = 0;
}
%}

%union {
    InfoToken  tok;   /* atributos lexicos de um terminal */
    NoAST     *no;    /* raiz da subarvore com os atributos sintetizados */
}

/* ---------- terminais ---------- */
%token <tok> TK_INT    "int"
%token <tok> TK_FLOAT  "float"
%token <tok> TK_DOUBLE "double"
%token <tok> TK_LONG   "long"
%token <tok> TK_BOOL   "bool"
%token <tok> TK_CHAR   "char"
%token <tok> TK_STRING "string"
%token <tok> TK_VOID   "void"

%token <tok> TK_IF     "if"
%token <tok> TK_ELSE   "else"
%token <tok> TK_WHILE  "while"
%token <tok> TK_FOR    "for"
%token <tok> TK_DO     "do"
%token <tok> TK_RETURN "return"
%token <tok> TK_BREAK  "break"
%token <tok> TK_IMPORT "import"
%token <tok> TK_READ   "read"
%token <tok> TK_WRITE  "write"
%token <tok> TK_DEF    "def"
%token <tok> TK_RESERVADA_LIVRE "palavra reservada"

%token <tok> TK_ID         "identificador"
%token <tok> TK_LIT_INT    "literal inteiro"
%token <tok> TK_LIT_FLOAT  "literal real"
%token <tok> TK_LIT_STRING "literal string"
%token <tok> TK_LIT_CHAR   "literal caractere"

%token <tok> TK_INCR        "++"
%token <tok> TK_DECR        "--"
%token <tok> TK_ATRIB_SOMA  "+="
%token <tok> TK_ATRIB_SUB   "-="
%token <tok> TK_ATRIB_MULT  "*="
%token <tok> TK_ATRIB_DIV   "/="

/* apelidos usados nas mensagens de erro do parser */
%token TK_OU          "||"
%token TK_E           "&&"
%token TK_IGUAL       "=="
%token TK_DIFERENTE   "!="
%token TK_MENOR_IGUAL "<="
%token TK_MAIOR_IGUAL ">="
%token TK_SHL         "<<"
%token TK_SHR         ">>"

/* ---------- precedencia e associatividade dos operadores ----------
 * E este bloco que substitui a cascata de regras (expressao_logica,
 * expressao_relacional, termo, fator...) usada na versao anterior: os
 * operadores sao declarados aqui, do menor para o maior nivel de prioridade. */
%left  <tok> TK_OU
%left  <tok> TK_E
%left  <tok> '|'
%left  <tok> '^'
%left  <tok> '&'
%left  <tok> TK_IGUAL TK_DIFERENTE
%left  <tok> '<' '>' TK_MENOR_IGUAL TK_MAIOR_IGUAL
%left  <tok> TK_SHL TK_SHR
%left  <tok> '+' '-'
%left  <tok> '*' '/'
%right UNARIO

/* ---------- nao-terminais ---------- */
%type <no> programa lista_imports declaracao_biblioteca lista_funcoes
%type <no> declaracao_funcao cabecalho_funcao opt_def
%type <no> parametros_opt lista_parametros parametro
%type <no> tipo bloco lista_comandos comando
%type <no> declaracao_variavel atribuicao atribuicao_simples incremento
%type <no> condicional repeticao laco_while laco_for laco_do_while
%type <no> inicializacao_for passo_for
%type <no> comando_leitura comando_escrita comando_retorno chamada_comando
%type <no> chamada_funcao argumentos_opt lista_argumentos expressao
%type <tok> palavra_tipo operador_atribuicao

%error-verbose
%start programa

%%

/* ---------- 1. programa ::= { declaracao_biblioteca } { declaracao_funcao } ---------- */
programa
    : lista_imports lista_funcoes
      {
        $$ = no_regra("PROGRAMA", 1, 2, $1, $2);
        raiz_arvore = $$;
      }
    ;

lista_imports
    : /* vazio */                            { $$ = no_criar("IMPORTS", 1); }
    | lista_imports declaracao_biblioteca    { $$ = $1; no_add_filho($$, $2); }
    ;

/* ---------- 2. declaracao_biblioteca ::= "import" (identificador | string) ";" ---------- */
declaracao_biblioteca
    : TK_IMPORT TK_ID ';'
      { $$ = no_regra("DECLARACAO_BIBLIOTECA", $1.linha, 1, folha($2)); }
    | TK_IMPORT TK_LIT_STRING ';'
      { $$ = no_regra("DECLARACAO_BIBLIOTECA", $1.linha, 1, folha($2)); }
    ;

lista_funcoes
    : /* vazio */                      { $$ = no_criar("FUNCOES", 1); }
    | lista_funcoes declaracao_funcao  { $$ = $1; no_add_filho($$, $2); }
    ;

/* ---------- 3. declaracao_funcao ::= ["def"] tipo id "(" [parametros] ")" bloco ---------- */
declaracao_funcao
    : cabecalho_funcao parametros_opt ')' bloco
      {
        $$ = $1;
        no_add_filho($$, $2);
        no_add_filho($$, $4);
        finalizar_funcao($4->linha);
      }
    ;

/*
 * O cabecalho e reduzido ANTES do corpo da funcao: e assim que a funcao entra na
 * tabela de simbolos a tempo de ser usada recursivamente e que os atributos
 * herdados "funcao_atual" e "tipo_retorno_atual" ficam disponiveis para o bloco.
 */
cabecalho_funcao
    : opt_def tipo TK_ID '('
      {
        NoAST *no = no_rotulado("DECLARACAO_FUNCAO", $3.lexema, $3.linha);

        no_set_tipo(no, $2->tipo);
        no_add_filho(no, $1);
        no_add_filho(no, $2);

        if (tabela_simbolos_declarar($3.lexema, $2->tipo, CAT_FUNCAO, $3.linha) == NULL) {
            Simbolo *existente = tabela_simbolos_buscar($3.lexema);
            semantica_erro($3.linha, "Redeclaracao de funcao",
                           "'%s' ja foi declarado na linha %d",
                           $3.lexema, existente ? existente->linha_decl : 0);
        }

        strncpy(funcao_atual, $3.lexema, sizeof(funcao_atual) - 1);
        funcao_atual[sizeof(funcao_atual) - 1] = '\0';
        strncpy(tipo_retorno_atual, $2->tipo, sizeof(tipo_retorno_atual) - 1);
        tipo_retorno_atual[sizeof(tipo_retorno_atual) - 1] = '\0';
        funcao_tem_retorno = 0;
        tabela_simbolos_abrir_escopo($3.lexema);

        $$ = no;
      }
    ;

opt_def
    : /* vazio */   { $$ = NULL; }
    | TK_DEF        { $$ = folha($1); }
    ;

parametros_opt
    : /* vazio */       { $$ = no_criar("LISTA_PARAMETROS", 0); }
    | lista_parametros  { $$ = $1; }
    ;

/* ---------- 4. lista_parametros ::= parametro { "," parametro } ---------- */
lista_parametros
    : parametro
      { $$ = no_regra("LISTA_PARAMETROS", $1->linha, 1, $1); }
    | lista_parametros ',' parametro
      { $$ = $1; no_add_filho($$, $3); }
    ;

/* ---------- 5. parametro ::= tipo identificador ----------
 * Declara o parametro no escopo da funcao e acrescenta seu tipo a assinatura. */
parametro
    : tipo TK_ID
      {
        $$ = no_rotulado("PARAMETRO", $2.lexema, $2.linha);
        no_set_tipo($$, $1->tipo);
        no_add_filho($$, $1);

        if (tabela_simbolos_declarar($2.lexema, $1->tipo, CAT_PARAMETRO, $2.linha) == NULL) {
            semantica_erro($2.linha, "Redeclaracao de parametro",
                           "o parametro '%s' aparece duas vezes na funcao '%s'",
                           $2.lexema, funcao_atual);
        }
        if (strcmp($1->tipo, "void") == 0) {
            semantica_erro($2.linha, "Tipo invalido em parametro",
                           "o parametro '%s' nao pode ser do tipo void", $2.lexema);
        }
        tabela_simbolos_add_parametro(funcao_atual, $1->tipo);
      }
    ;

/* ---------- 6. tipo ::= int | float | double | long | bool | char | string | void ---------- */
tipo
    : palavra_tipo
      {
        $$ = no_criar($1.lexema, $1.linha);
        no_set_tipo($$, $1.lexema);
      }
    ;

palavra_tipo
    : TK_INT    { $$ = $1; }
    | TK_FLOAT  { $$ = $1; }
    | TK_DOUBLE { $$ = $1; }
    | TK_LONG   { $$ = $1; }
    | TK_BOOL   { $$ = $1; }
    | TK_CHAR   { $$ = $1; }
    | TK_STRING { $$ = $1; }
    | TK_VOID   { $$ = $1; }
    ;

/* ---------- 7. bloco ::= "{" { comando } "}" ---------- */
bloco
    : '{' lista_comandos '}'
      { $$ = $2; }
    /* recuperacao: quando o erro nao termina em ';', o bloco e fechado em '}' */
    | '{' lista_comandos error '}'
      { $$ = $2; no_add_filho($$, no_criar("COMANDO_COM_ERRO", linha_token)); }
    ;

lista_comandos
    : /* vazio */            { $$ = no_criar("BLOCO", linha_token); }
    | lista_comandos comando { $$ = $1; no_add_filho($$, $2); }
    ;

/* ---------- 8. comando ::= alternativas ---------- */
comando
    : declaracao_variavel  { $$ = $1; }
    | atribuicao           { $$ = $1; }
    | incremento ';'       { $$ = $1; }
    | condicional          { $$ = $1; }
    | repeticao            { $$ = $1; }
    | comando_leitura      { $$ = $1; }
    | comando_escrita      { $$ = $1; }
    | comando_retorno      { $$ = $1; }
    | chamada_comando      { $$ = $1; }
    | bloco                { $$ = $1; }
    | ';'                  { $$ = no_criar("COMANDO_VAZIO", linha_token); }
    | TK_BREAK ';'
      {
        $$ = no_criar("COMANDO_BREAK", $1.linha);
        if (profundidade_laco == 0) {
            semantica_erro($1.linha, "Comando break fora de laco",
                           "'break' so pode aparecer dentro de while, for ou do-while");
        }
      }
    /* recuperacao de erro: descarta a entrada ate o proximo ';' */
    | error ';'            { $$ = no_criar("COMANDO_COM_ERRO", linha_token); }
    ;

/* ---------- 9. declaracao_variavel ::= tipo identificador ["=" expressao] ";" ----------
 * O tipo declarado e o atributo herdado usado para conferir a inicializacao. */
declaracao_variavel
    : tipo TK_ID ';'
      {
        $$ = no_rotulado("DECLARACAO_VARIAVEL", $2.lexema, $2.linha);
        no_set_tipo($$, $1->tipo);
        no_add_filho($$, $1);

        if (strcmp($1->tipo, "void") == 0) {
            semantica_erro($2.linha, "Tipo invalido em declaracao",
                           "a variavel '%s' nao pode ser do tipo void", $2.lexema);
        }
        if (tabela_simbolos_declarar($2.lexema, $1->tipo, CAT_VARIAVEL, $2.linha) == NULL) {
            Simbolo *existente = tabela_simbolos_buscar_escopo_atual($2.lexema);
            semantica_erro($2.linha, "Redeclaracao de variavel",
                           "'%s' ja foi declarado na linha %d",
                           $2.lexema, existente ? existente->linha_decl : 0);
        }
      }
    | tipo TK_ID '=' expressao ';'
      {
        $$ = no_rotulado("DECLARACAO_VARIAVEL", $2.lexema, $2.linha);
        no_set_tipo($$, $1->tipo);
        no_add_filho($$, $1);
        no_add_filho($$, $4);

        if (strcmp($1->tipo, "void") == 0) {
            semantica_erro($2.linha, "Tipo invalido em declaracao",
                           "a variavel '%s' nao pode ser do tipo void", $2.lexema);
        }
        if (tabela_simbolos_declarar($2.lexema, $1->tipo, CAT_VARIAVEL, $2.linha) == NULL) {
            Simbolo *existente = tabela_simbolos_buscar_escopo_atual($2.lexema);
            semantica_erro($2.linha, "Redeclaracao de variavel",
                           "'%s' ja foi declarado na linha %d",
                           $2.lexema, existente ? existente->linha_decl : 0);
        }
        verificar_atribuicao($1->tipo, $4->tipo, $2.lexema, $2.linha);
        tabela_simbolos_marcar_inicializada($2.lexema);
      }
    ;

/* ---------- 10/11. atribuicao ::= identificador op_atribuicao expressao ";" ---------- */
atribuicao
    : atribuicao_simples ';'   { $$ = $1; }
    ;

atribuicao_simples
    : TK_ID operador_atribuicao expressao
      {
        Simbolo *destino = tabela_simbolos_buscar($1.lexema);
        const char *tipo_destino = "indefinido";

        $$ = no_rotulado("ATRIBUICAO", $2.lexema, $1.linha);
        no_add_filho($$, folha($1));
        no_add_filho($$, $3);

        if (!destino) {
            semantica_erro($1.linha, "Variavel nao declarada",
                           "identificador '%s' usado sem declaracao previa", $1.lexema);
        } else if (destino->categoria == CAT_FUNCAO) {
            semantica_erro($1.linha, "Destino invalido em atribuicao",
                           "'%s' e uma funcao e nao pode receber um valor", $1.lexema);
        } else {
            tipo_destino = destino->tipo;
            destino->ocorrencias++;

            /* "+=", "-=", "*=" e "/=" leem a variavel antes de escrever nela */
            if (strcmp($2.lexema, "=") != 0 && !destino->inicializada && !destino->avisado) {
                semantica_erro($1.linha, "Variavel nao inicializada",
                               "'%s' e usado no operador '%s' antes de receber um valor",
                               $1.lexema, $2.lexema);
                destino->avisado = 1;
            }
            verificar_atribuicao(tipo_destino, $3->tipo, $1.lexema, $1.linha);
            destino->inicializada = 1;
        }
        no_set_tipo($$, tipo_destino);
      }
    ;

operador_atribuicao
    : '='           { strcpy($$.lexema, "="); $$.linha = linha_token; $$.coluna = 0; }
    | TK_ATRIB_SOMA { $$ = $1; }
    | TK_ATRIB_SUB  { $$ = $1; }
    | TK_ATRIB_MULT { $$ = $1; }
    | TK_ATRIB_DIV  { $$ = $1; }
    ;

/* ---------- 12. incremento ::= identificador ("++" | "--") ---------- */
incremento
    : TK_ID TK_INCR
      {
        $$ = no_rotulado("INCREMENTO", "++", $1.linha);
        no_add_filho($$, folha($1));
        no_set_tipo($$, semantica_tipo_operacao("aritmetica",
                        usar_identificador($1.lexema, $1.linha), "++", "int", $1.linha));
      }
    | TK_ID TK_DECR
      {
        $$ = no_rotulado("INCREMENTO", "--", $1.linha);
        no_add_filho($$, folha($1));
        no_set_tipo($$, semantica_tipo_operacao("aritmetica",
                        usar_identificador($1.lexema, $1.linha), "--", "int", $1.linha));
      }
    ;

/* ---------- 13. condicional ::= "if" "(" expressao ")" bloco ["else" (bloco|condicional)] ---------- */
condicional
    : TK_IF '(' expressao ')' bloco
      {
        $$ = no_regra("CONDICIONAL_IF", $1.linha, 2, $3, $5);
        verificar_condicao($3, "if");
      }
    | TK_IF '(' expressao ')' bloco TK_ELSE bloco
      {
        $$ = no_regra("CONDICIONAL_IF_ELSE", $1.linha, 3, $3, $5, $7);
        verificar_condicao($3, "if");
      }
    | TK_IF '(' expressao ')' bloco TK_ELSE condicional
      {
        $$ = no_regra("CONDICIONAL_IF_ELSE", $1.linha, 3, $3, $5, $7);
        verificar_condicao($3, "if");
      }
    ;

/* ---------- 14. repeticao ::= laco_while | laco_for | laco_do_while ---------- */
repeticao
    : laco_while    { $$ = $1; }
    | laco_for      { $$ = $1; }
    | laco_do_while { $$ = $1; }
    ;

/* As acoes intermediarias "{ profundidade_laco++; }" implementam o atributo
 * herdado que permite validar o comando break dentro do corpo do laco. */

/* ---------- 15. laco_while ::= "while" "(" expressao ")" bloco ---------- */
laco_while
    : TK_WHILE '(' expressao ')' { profundidade_laco++; } bloco
      {
        $$ = no_regra("LACO_WHILE", $1.linha, 2, $3, $6);
        verificar_condicao($3, "while");
        profundidade_laco--;
      }
    ;

/* ---------- 16. laco_for ::= "for" "(" inicializacao expressao ";" passo ")" bloco ---------- */
laco_for
    : TK_FOR '(' inicializacao_for expressao ';' passo_for ')' { profundidade_laco++; } bloco
      {
        $$ = no_regra("LACO_FOR", $1.linha, 4, $3, $4, $6, $9);
        verificar_condicao($4, "for");
        profundidade_laco--;
      }
    ;

inicializacao_for
    : declaracao_variavel { $$ = $1; }
    | atribuicao          { $$ = $1; }
    ;

passo_for
    : incremento         { $$ = $1; }
    | atribuicao_simples { $$ = $1; }
    ;

/* ---------- 17. laco_do_while ::= "do" bloco "while" "(" expressao ")" ";" ---------- */
laco_do_while
    : TK_DO { profundidade_laco++; } bloco TK_WHILE '(' expressao ')' ';'
      {
        $$ = no_regra("LACO_DO_WHILE", $1.linha, 2, $3, $6);
        verificar_condicao($6, "do-while");
        profundidade_laco--;
      }
    ;

/* ---------- 18. comando_leitura ::= "read" "(" identificador ")" ";" ----------
 * A leitura e uma escrita na variavel: ela passa a contar como inicializada. */
comando_leitura
    : TK_READ '(' TK_ID ')' ';'
      {
        Simbolo *destino = tabela_simbolos_buscar($3.lexema);

        $$ = no_regra("COMANDO_LEITURA", $1.linha, 1, folha($3));

        if (!destino || destino->categoria == CAT_FUNCAO) {
            semantica_erro($3.linha, "Variavel nao declarada",
                           "'%s' nao e uma variavel valida para leitura", $3.lexema);
            no_set_tipo($$, "indefinido");
        } else {
            destino->ocorrencias++;
            destino->inicializada = 1;
            no_set_tipo($$, destino->tipo);
        }
      }
    ;

/* ---------- 19. comando_escrita ::= "write" "(" expressao ")" ";" ---------- */
comando_escrita
    : TK_WRITE '(' expressao ')' ';'
      {
        $$ = no_regra("COMANDO_ESCRITA", $1.linha, 1, $3);
        no_set_tipo($$, $3->tipo);
        if (strcmp($3->tipo, "void") == 0) {
            semantica_erro($1.linha, "Argumento invalido em write",
                           "nao e possivel escrever um valor do tipo void");
        }
      }
    ;

/* ---------- 20. comando_retorno ::= "return" [expressao] ";" ----------
 * Compara o tipo sintetizado da expressao com o atributo herdado
 * "tipo de retorno da funcao atual". */
comando_retorno
    : TK_RETURN ';'
      {
        $$ = no_criar("COMANDO_RETORNO", $1.linha);
        no_set_tipo($$, "void");
        funcao_tem_retorno = 1;

        if (funcao_atual[0] && tipo_retorno_atual[0] &&
            strcmp(tipo_retorno_atual, "void") != 0 &&
            strcmp(tipo_retorno_atual, "indefinido") != 0) {
            semantica_erro($1.linha, "Tipo de retorno incompativel",
                           "funcao '%s' deve retornar um valor do tipo '%s'",
                           funcao_atual, tipo_retorno_atual);
        }
      }
    | TK_RETURN expressao ';'
      {
        $$ = no_regra("COMANDO_RETORNO", $1.linha, 1, $2);
        no_set_tipo($$, $2->tipo);
        funcao_tem_retorno = 1;

        if (funcao_atual[0]) {
            if (strcmp(tipo_retorno_atual, "void") == 0) {
                semantica_erro($1.linha, "Tipo de retorno incompativel",
                               "funcao '%s' e do tipo void e nao pode retornar um valor",
                               funcao_atual);
            } else if (!semantica_tipos_compativeis(tipo_retorno_atual, $2->tipo)) {
                semantica_erro($1.linha, "Tipo de retorno incompativel",
                               "funcao '%s' deve retornar '%s', mas a expressao e do tipo '%s'",
                               funcao_atual, tipo_retorno_atual, $2->tipo);
            }
        }
      }
    ;

chamada_comando
    : chamada_funcao ';'   { $$ = $1; }
    ;

/* ---------- 21/22. chamada_funcao ::= identificador "(" [argumentos] ")" ----------
 * Confere existencia, numero de argumentos e tipo de cada argumento contra a
 * assinatura guardada na tabela de simbolos. */
chamada_funcao
    : TK_ID '(' argumentos_opt ')'
      {
        Simbolo *f = tabela_simbolos_buscar($1.lexema);

        $$ = no_rotulado("CHAMADA_FUNCAO", $1.lexema, $1.linha);
        no_add_filho($$, $3);
        no_set_tipo($$, "indefinido");

        if (!f) {
            semantica_erro($1.linha, "Funcao nao declarada",
                           "funcao '%s' nao foi declarada", $1.lexema);
        } else if (f->categoria != CAT_FUNCAO) {
            semantica_erro($1.linha, "Identificador nao e funcao",
                           "'%s' foi declarado como variavel do tipo '%s' e nao pode ser chamado",
                           $1.lexema, f->tipo);
        } else {
            f->ocorrencias++;
            no_set_tipo($$, f->tipo);

            if (f->n_parametros != $3->n_filhos) {
                semantica_erro($1.linha, "Numero de argumentos incompativel",
                               "funcao '%s' espera %d argumento(s), mas recebeu %d",
                               $1.lexema, f->n_parametros, $3->n_filhos);
            } else {
                int i;
                for (i = 0; i < $3->n_filhos; i++) {
                    if (!semantica_tipos_compativeis(f->tipos_parametros[i], $3->filhos[i]->tipo)) {
                        semantica_erro($1.linha, "Tipo de argumento incompativel",
                                       "argumento %d de '%s' espera tipo '%s', mas recebeu '%s'",
                                       i + 1, $1.lexema, f->tipos_parametros[i],
                                       $3->filhos[i]->tipo);
                    }
                }
            }
        }
      }
    ;

argumentos_opt
    : /* vazio */       { $$ = no_criar("LISTA_ARGUMENTOS", linha_token); }
    | lista_argumentos  { $$ = $1; }
    ;

lista_argumentos
    : expressao                       { $$ = no_regra("LISTA_ARGUMENTOS", $1->linha, 1, $1); }
    | lista_argumentos ',' expressao  { $$ = $1; no_add_filho($$, $3); }
    ;

/* ---------- 23 a 30. expressao ----------
 * Uma unica producao recursiva: a precedencia e a associatividade sao resolvidas
 * pelas diretivas %left/%right declaradas acima. */
expressao
    : expressao TK_OU expressao          { $$ = operacao_binaria("OPERACAO_LOGICA", "logica", $1, $2, $3); }
    | expressao TK_E expressao           { $$ = operacao_binaria("OPERACAO_LOGICA", "logica", $1, $2, $3); }
    | expressao '|' expressao            { $$ = operacao_binaria("OPERACAO_BITWISE", "bitwise", $1, $2, $3); }
    | expressao '^' expressao            { $$ = operacao_binaria("OPERACAO_BITWISE", "bitwise", $1, $2, $3); }
    | expressao '&' expressao            { $$ = operacao_binaria("OPERACAO_BITWISE", "bitwise", $1, $2, $3); }
    | expressao TK_SHL expressao         { $$ = operacao_binaria("OPERACAO_BITWISE", "bitwise", $1, $2, $3); }
    | expressao TK_SHR expressao         { $$ = operacao_binaria("OPERACAO_BITWISE", "bitwise", $1, $2, $3); }
    | expressao TK_IGUAL expressao       { $$ = operacao_binaria("OPERACAO_RELACIONAL", "relacional", $1, $2, $3); }
    | expressao TK_DIFERENTE expressao   { $$ = operacao_binaria("OPERACAO_RELACIONAL", "relacional", $1, $2, $3); }
    | expressao TK_MENOR_IGUAL expressao { $$ = operacao_binaria("OPERACAO_RELACIONAL", "relacional", $1, $2, $3); }
    | expressao TK_MAIOR_IGUAL expressao { $$ = operacao_binaria("OPERACAO_RELACIONAL", "relacional", $1, $2, $3); }
    | expressao '<' expressao            { $$ = operacao_binaria("OPERACAO_RELACIONAL", "relacional", $1, $2, $3); }
    | expressao '>' expressao            { $$ = operacao_binaria("OPERACAO_RELACIONAL", "relacional", $1, $2, $3); }
    | expressao '+' expressao            { $$ = operacao_binaria("OPERACAO_ARITMETICA", "aritmetica", $1, $2, $3); }
    | expressao '-' expressao            { $$ = operacao_binaria("OPERACAO_ARITMETICA", "aritmetica", $1, $2, $3); }
    | expressao '*' expressao            { $$ = operacao_binaria("OPERACAO_ARITMETICA", "aritmetica", $1, $2, $3); }
    | expressao '/' expressao            { $$ = operacao_binaria("OPERACAO_ARITMETICA", "aritmetica", $1, $2, $3); }
    | '-' expressao %prec UNARIO
      {
        $$ = no_regra("OPERACAO_UNARIA (-)", $2->linha, 1, $2);
        no_set_tipo($$, semantica_tipo_operacao("aritmetica", "int", "-", $2->tipo, $2->linha));
        if ($2->eh_constante) no_set_constante($$, -$2->valor);
      }
    | '!' expressao %prec UNARIO
      {
        $$ = no_regra("OPERACAO_UNARIA (!)", $2->linha, 1, $2);
        no_set_tipo($$, "bool");
        if (!semantica_tipo_eh_condicao($2->tipo)) {
            semantica_erro($2->linha, "Tipo incompativel em expressao logica",
                           "operador '!' nao se aplica ao tipo '%s'", $2->tipo);
        }
      }
    | '~' expressao %prec UNARIO
      {
        $$ = no_regra("OPERACAO_UNARIA (~)", $2->linha, 1, $2);
        no_set_tipo($$, semantica_tipo_operacao("bitwise", "int", "~", $2->tipo, $2->linha));
      }
    | '(' expressao ')'
      { $$ = $2; }
    | chamada_funcao
      {
        $$ = $1;
        if (strcmp($1->tipo, "void") == 0) {
            semantica_erro($1->linha, "Uso de valor void",
                           "o resultado de uma funcao void nao pode ser usado em expressao");
        }
      }
    | TK_ID
      {
        $$ = folha($1);
        no_set_tipo($$, usar_identificador($1.lexema, $1.linha));
      }
    | TK_LIT_INT
      {
        $$ = folha($1);
        no_set_tipo($$, "int");
        no_set_constante($$, atof($1.lexema));
      }
    | TK_LIT_FLOAT
      {
        $$ = folha($1);
        no_set_tipo($$, "float");
        no_set_constante($$, atof($1.lexema));
      }
    | TK_LIT_STRING  { $$ = folha($1); no_set_tipo($$, "string"); }
    | TK_LIT_CHAR    { $$ = folha($1); no_set_tipo($$, "char");   }
    ;

%%

/* ---------- tratamento dos erros sintaticos ---------- */

/* Troca "$end" pelo texto em portugues dentro da mensagem do bison */
static void trocar_fim_de_arquivo(const char *origem, char *destino, size_t tamanho) {
    const char *marca;

    destino[0] = '\0';
    while ((marca = strstr(origem, "$end")) != NULL &&
           strlen(destino) + (size_t)(marca - origem) + 20 < tamanho) {
        strncat(destino, origem, (size_t)(marca - origem));
        strcat(destino, "fim do arquivo");
        origem = marca + 4;
    }
    strncat(destino, origem, tamanho - strlen(destino) - 1);
}

/*
 * Converte a mensagem gerada pelo bison ("syntax error, unexpected X,
 * expecting Y") para o formato em portugues usado no relatorio de erros.
 */
static void traduzir_mensagem(const char *mensagem, char *destino, size_t tamanho) {
    char texto[220];
    const char *encontrado;
    const char *esperado;

    trocar_fim_de_arquivo(mensagem, texto, sizeof(texto));

    encontrado = strstr(texto, "unexpected ");
    esperado   = strstr(texto, "expecting ");

    if (!encontrado) {
        snprintf(destino, tamanho, "construcao invalida");
        return;
    }
    encontrado += strlen("unexpected ");

    if (esperado && esperado > encontrado) {
        char lido[100];
        size_t n = (size_t)(esperado - encontrado);

        while (n > 0 && (encontrado[n - 1] == ' ' || encontrado[n - 1] == ',')) n--;
        if (n >= sizeof(lido)) n = sizeof(lido) - 1;
        memcpy(lido, encontrado, n);
        lido[n] = '\0';

        snprintf(destino, tamanho, "encontrado %s, esperado %s",
                 lido, esperado + strlen("expecting "));
    } else {
        snprintf(destino, tamanho, "encontrado %s", encontrado);
    }
}

void yyerror(const char *mensagem) {
    char detalhe[180];

    if (n_erros_sintaticos >= MAX_ERROS_SINTATICOS) return;

    traduzir_mensagem(mensagem, detalhe, sizeof(detalhe));
    snprintf(erros_sintaticos[n_erros_sintaticos], sizeof(erros_sintaticos[0]),
             "Erro sintatico (L:%d): %s", linha_token, detalhe);
    n_erros_sintaticos++;
}

/* ---------- interface usada pelo programa principal ---------- */

NoAST* sintatico_executar(void) {
    n_erros_sintaticos = 0;
    raiz_arvore = NULL;
    funcao_atual[0] = '\0';
    tipo_retorno_atual[0] = '\0';
    funcao_tem_retorno = 0;
    profundidade_laco = 0;

    yyparse();
    return raiz_arvore;
}

int sintatico_quantidade_erros(void) {
    return n_erros_sintaticos;
}

void sintatico_imprimir_erros(FILE *saida) {
    int i;
    if (!saida) return;
    for (i = 0; i < n_erros_sintaticos; i++) {
        fprintf(saida, "%s\n", erros_sintaticos[i]);
    }
}
