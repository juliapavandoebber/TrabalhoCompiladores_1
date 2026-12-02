
/* A Bison parser, made by GNU Bison 2.4.1.  */

/* Skeleton implementation for Bison's Yacc-like parsers in C
   
      Copyright (C) 1984, 1989, 1990, 2000, 2001, 2002, 2003, 2004, 2005, 2006
   Free Software Foundation, Inc.
   
   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
   
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   
   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <http://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.
   
   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output.  */
#define YYBISON 1

/* Bison version.  */
#define YYBISON_VERSION "2.4.1"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1

/* Using locations.  */
#define YYLSP_NEEDED 0



/* Copy the first part of user declarations.  */

/* Line 189 of yacc.c  */
#line 20 "trab_1.y"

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


/* Line 189 of yacc.c  */
#line 213 "trab_1.tab.c"

/* Enabling traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif

/* Enabling verbose error messages.  */
#ifdef YYERROR_VERBOSE
# undef YYERROR_VERBOSE
# define YYERROR_VERBOSE 1
#else
# define YYERROR_VERBOSE 1
#endif

/* Enabling the token table.  */
#ifndef YYTOKEN_TABLE
# define YYTOKEN_TABLE 0
#endif


/* Tokens.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
   /* Put the tokens into the symbol table, so that GDB and other debuggers
      know about them.  */
   enum yytokentype {
     TK_INT = 258,
     TK_FLOAT = 259,
     TK_DOUBLE = 260,
     TK_LONG = 261,
     TK_BOOL = 262,
     TK_CHAR = 263,
     TK_STRING = 264,
     TK_VOID = 265,
     TK_IF = 266,
     TK_ELSE = 267,
     TK_WHILE = 268,
     TK_FOR = 269,
     TK_DO = 270,
     TK_RETURN = 271,
     TK_BREAK = 272,
     TK_IMPORT = 273,
     TK_READ = 274,
     TK_WRITE = 275,
     TK_DEF = 276,
     TK_RESERVADA_LIVRE = 277,
     TK_ID = 278,
     TK_LIT_INT = 279,
     TK_LIT_FLOAT = 280,
     TK_LIT_STRING = 281,
     TK_LIT_CHAR = 282,
     TK_INCR = 283,
     TK_DECR = 284,
     TK_ATRIB_SOMA = 285,
     TK_ATRIB_SUB = 286,
     TK_ATRIB_MULT = 287,
     TK_ATRIB_DIV = 288,
     TK_OU = 289,
     TK_E = 290,
     TK_IGUAL = 291,
     TK_DIFERENTE = 292,
     TK_MENOR_IGUAL = 293,
     TK_MAIOR_IGUAL = 294,
     TK_SHL = 295,
     TK_SHR = 296,
     UNARIO = 297
   };
#endif



#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
typedef union YYSTYPE
{

/* Line 214 of yacc.c  */
#line 159 "trab_1.y"

    InfoToken  tok;   /* atributos lexicos de um terminal */
    NoAST     *no;    /* raiz da subarvore com os atributos sintetizados */



/* Line 214 of yacc.c  */
#line 298 "trab_1.tab.c"
} YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
#endif


/* Copy the second part of user declarations.  */


/* Line 264 of yacc.c  */
#line 310 "trab_1.tab.c"

#ifdef short
# undef short
#endif

#ifdef YYTYPE_UINT8
typedef YYTYPE_UINT8 yytype_uint8;
#else
typedef unsigned char yytype_uint8;
#endif

#ifdef YYTYPE_INT8
typedef YYTYPE_INT8 yytype_int8;
#elif (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
typedef signed char yytype_int8;
#else
typedef short int yytype_int8;
#endif

#ifdef YYTYPE_UINT16
typedef YYTYPE_UINT16 yytype_uint16;
#else
typedef unsigned short int yytype_uint16;
#endif

#ifdef YYTYPE_INT16
typedef YYTYPE_INT16 yytype_int16;
#else
typedef short int yytype_int16;
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif ! defined YYSIZE_T && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned int
# endif
#endif

#define YYSIZE_MAXIMUM ((YYSIZE_T) -1)

#ifndef YY_
# if YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(msgid) dgettext ("bison-runtime", msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(msgid) msgid
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YYUSE(e) ((void) (e))
#else
# define YYUSE(e) /* empty */
#endif

/* Identity function, used to suppress warnings about constant conditions.  */
#ifndef lint
# define YYID(n) (n)
#else
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static int
YYID (int yyi)
#else
static int
YYID (yyi)
    int yyi;
#endif
{
  return yyi;
}
#endif

#if ! defined yyoverflow || YYERROR_VERBOSE

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined _STDLIB_H && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#     ifndef _STDLIB_H
#      define _STDLIB_H 1
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's `empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (YYID (0))
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined _STDLIB_H \
       && ! ((defined YYMALLOC || defined malloc) \
	     && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef _STDLIB_H
#    define _STDLIB_H 1
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined _STDLIB_H && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined _STDLIB_H && (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* ! defined yyoverflow || YYERROR_VERBOSE */


#if (! defined yyoverflow \
     && (! defined __cplusplus \
	 || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yytype_int16 yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (sizeof (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (sizeof (yytype_int16) + sizeof (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

/* Copy COUNT objects from FROM to TO.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(To, From, Count) \
      __builtin_memcpy (To, From, (Count) * sizeof (*(From)))
#  else
#   define YYCOPY(To, From, Count)		\
      do					\
	{					\
	  YYSIZE_T yyi;				\
	  for (yyi = 0; yyi < (Count); yyi++)	\
	    (To)[yyi] = (From)[yyi];		\
	}					\
      while (YYID (0))
#  endif
# endif

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)				\
    do									\
      {									\
	YYSIZE_T yynewbytes;						\
	YYCOPY (&yyptr->Stack_alloc, Stack, yysize);			\
	Stack = &yyptr->Stack_alloc;					\
	yynewbytes = yystacksize * sizeof (*Stack) + YYSTACK_GAP_MAXIMUM; \
	yyptr += yynewbytes / sizeof (*yyptr);				\
      }									\
    while (YYID (0))

#endif

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  3
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   449

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  61
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  39
/* YYNRULES -- Number of rules.  */
#define YYNRULES  107
/* YYNRULES -- Number of states.  */
#define YYNSTATES  187

/* YYTRANSLATE(YYLEX) -- Bison symbol number corresponding to YYLEX.  */
#define YYUNDEFTOK  2
#define YYMAXUTOK   297

#define YYTRANSLATE(YYX)						\
  ((unsigned int) (YYX) <= YYMAXUTOK ? yytranslate[YYX] : YYUNDEFTOK)

/* YYTRANSLATE[YYLEX] -- Bison symbol number corresponding to YYLEX.  */
static const yytype_uint8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    59,     2,     2,     2,     2,    44,     2,
      54,    53,    49,    47,    55,    48,     2,    50,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,    52,
      45,    58,    46,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,    43,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,    56,    42,    57,    60,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    51
};

#if YYDEBUG
/* YYPRHS[YYN] -- Index of the first RHS symbol of rule number YYN in
   YYRHS.  */
static const yytype_uint16 yyprhs[] =
{
       0,     0,     3,     6,     7,    10,    14,    18,    19,    22,
      27,    32,    33,    35,    36,    38,    40,    44,    47,    49,
      51,    53,    55,    57,    59,    61,    63,    65,    69,    74,
      75,    78,    80,    82,    85,    87,    89,    91,    93,    95,
      97,    99,   101,   104,   107,   111,   117,   120,   124,   126,
     128,   130,   132,   134,   137,   140,   146,   154,   162,   164,
     166,   168,   169,   176,   177,   187,   189,   191,   193,   195,
     196,   205,   211,   217,   220,   224,   227,   232,   233,   235,
     237,   241,   245,   249,   253,   257,   261,   265,   269,   273,
     277,   281,   285,   289,   293,   297,   301,   305,   309,   312,
     315,   318,   322,   324,   326,   328,   330,   332
};

/* YYRHS -- A `-1'-separated list of the rules' RHS.  */
static const yytype_int8 yyrhs[] =
{
      62,     0,    -1,    63,    65,    -1,    -1,    63,    64,    -1,
      18,    23,    52,    -1,    18,    26,    52,    -1,    -1,    65,
      66,    -1,    67,    69,    53,    74,    -1,    68,    72,    23,
      54,    -1,    -1,    21,    -1,    -1,    70,    -1,    71,    -1,
      70,    55,    71,    -1,    72,    23,    -1,    73,    -1,     3,
      -1,     4,    -1,     5,    -1,     6,    -1,     7,    -1,     8,
      -1,     9,    -1,    10,    -1,    56,    75,    57,    -1,    56,
      75,     1,    57,    -1,    -1,    75,    76,    -1,    77,    -1,
      78,    -1,    81,    52,    -1,    82,    -1,    83,    -1,    92,
      -1,    93,    -1,    94,    -1,    95,    -1,    74,    -1,    52,
      -1,    17,    52,    -1,     1,    52,    -1,    72,    23,    52,
      -1,    72,    23,    58,    99,    52,    -1,    79,    52,    -1,
      23,    80,    99,    -1,    58,    -1,    30,    -1,    31,    -1,
      32,    -1,    33,    -1,    23,    28,    -1,    23,    29,    -1,
      11,    54,    99,    53,    74,    -1,    11,    54,    99,    53,
      74,    12,    74,    -1,    11,    54,    99,    53,    74,    12,
      82,    -1,    84,    -1,    86,    -1,    90,    -1,    -1,    13,
      54,    99,    53,    85,    74,    -1,    -1,    14,    54,    88,
      99,    52,    89,    53,    87,    74,    -1,    77,    -1,    78,
      -1,    81,    -1,    79,    -1,    -1,    15,    91,    74,    13,
      54,    99,    53,    52,    -1,    19,    54,    23,    53,    52,
      -1,    20,    54,    99,    53,    52,    -1,    16,    52,    -1,
      16,    99,    52,    -1,    96,    52,    -1,    23,    54,    97,
      53,    -1,    -1,    98,    -1,    99,    -1,    98,    55,    99,
      -1,    99,    34,    99,    -1,    99,    35,    99,    -1,    99,
      42,    99,    -1,    99,    43,    99,    -1,    99,    44,    99,
      -1,    99,    40,    99,    -1,    99,    41,    99,    -1,    99,
      36,    99,    -1,    99,    37,    99,    -1,    99,    38,    99,
      -1,    99,    39,    99,    -1,    99,    45,    99,    -1,    99,
      46,    99,    -1,    99,    47,    99,    -1,    99,    48,    99,
      -1,    99,    49,    99,    -1,    99,    50,    99,    -1,    48,
      99,    -1,    59,    99,    -1,    60,    99,    -1,    54,    99,
      53,    -1,    96,    -1,    23,    -1,    24,    -1,    25,    -1,
      26,    -1,    27,    -1
};

/* YYRLINE[YYN] -- source line where rule number YYN was defined.  */
static const yytype_uint16 yyrline[] =
{
       0,   245,   245,   253,   254,   259,   261,   266,   267,   272,
     287,   314,   315,   319,   320,   325,   327,   334,   355,   363,
     364,   365,   366,   367,   368,   369,   370,   375,   378,   383,
     384,   389,   390,   391,   392,   393,   394,   395,   396,   397,
     398,   399,   400,   409,   415,   432,   456,   460,   494,   495,
     496,   497,   498,   503,   510,   521,   526,   531,   540,   541,
     542,   550,   550,   560,   560,   569,   570,   574,   575,   580,
     580,   591,   611,   626,   640,   661,   668,   707,   708,   712,
     713,   720,   721,   722,   723,   724,   725,   726,   727,   728,
     729,   730,   731,   732,   733,   734,   735,   736,   737,   743,
     752,   757,   759,   767,   772,   778,   784,   785
};
#endif

#if YYDEBUG || YYERROR_VERBOSE || YYTOKEN_TABLE
/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "$end", "error", "$undefined", "\"int\"", "\"float\"", "\"double\"",
  "\"long\"", "\"bool\"", "\"char\"", "\"string\"", "\"void\"", "\"if\"",
  "\"else\"", "\"while\"", "\"for\"", "\"do\"", "\"return\"", "\"break\"",
  "\"import\"", "\"read\"", "\"write\"", "\"def\"",
  "\"palavra reservada\"", "\"identificador\"", "\"literal inteiro\"",
  "\"literal real\"", "\"literal string\"", "\"literal caractere\"",
  "\"++\"", "\"--\"", "\"+=\"", "\"-=\"", "\"*=\"", "\"/=\"", "\"||\"",
  "\"&&\"", "\"==\"", "\"!=\"", "\"<=\"", "\">=\"", "\"<<\"", "\">>\"",
  "'|'", "'^'", "'&'", "'<'", "'>'", "'+'", "'-'", "'*'", "'/'", "UNARIO",
  "';'", "')'", "'('", "','", "'{'", "'}'", "'='", "'!'", "'~'", "$accept",
  "programa", "lista_imports", "declaracao_biblioteca", "lista_funcoes",
  "declaracao_funcao", "cabecalho_funcao", "opt_def", "parametros_opt",
  "lista_parametros", "parametro", "tipo", "palavra_tipo", "bloco",
  "lista_comandos", "comando", "declaracao_variavel", "atribuicao",
  "atribuicao_simples", "operador_atribuicao", "incremento", "condicional",
  "repeticao", "laco_while", "$@1", "laco_for", "$@2", "inicializacao_for",
  "passo_for", "laco_do_while", "$@3", "comando_leitura",
  "comando_escrita", "comando_retorno", "chamada_comando",
  "chamada_funcao", "argumentos_opt", "lista_argumentos", "expressao", 0
};
#endif

# ifdef YYPRINT
/* YYTOKNUM[YYLEX-NUM] -- Internal token number corresponding to
   token YYLEX-NUM.  */
static const yytype_uint16 yytoknum[] =
{
       0,   256,   257,   258,   259,   260,   261,   262,   263,   264,
     265,   266,   267,   268,   269,   270,   271,   272,   273,   274,
     275,   276,   277,   278,   279,   280,   281,   282,   283,   284,
     285,   286,   287,   288,   289,   290,   291,   292,   293,   294,
     295,   296,   124,    94,    38,    60,    62,    43,    45,    42,
      47,   297,    59,    41,    40,    44,   123,   125,    61,    33,
     126
};
# endif

/* YYR1[YYN] -- Symbol number of symbol that rule YYN derives.  */
static const yytype_uint8 yyr1[] =
{
       0,    61,    62,    63,    63,    64,    64,    65,    65,    66,
      67,    68,    68,    69,    69,    70,    70,    71,    72,    73,
      73,    73,    73,    73,    73,    73,    73,    74,    74,    75,
      75,    76,    76,    76,    76,    76,    76,    76,    76,    76,
      76,    76,    76,    76,    77,    77,    78,    79,    80,    80,
      80,    80,    80,    81,    81,    82,    82,    82,    83,    83,
      83,    85,    84,    87,    86,    88,    88,    89,    89,    91,
      90,    92,    93,    94,    94,    95,    96,    97,    97,    98,
      98,    99,    99,    99,    99,    99,    99,    99,    99,    99,
      99,    99,    99,    99,    99,    99,    99,    99,    99,    99,
      99,    99,    99,    99,    99,    99,    99,    99
};

/* YYR2[YYN] -- Number of symbols composing right hand side of rule YYN.  */
static const yytype_uint8 yyr2[] =
{
       0,     2,     2,     0,     2,     3,     3,     0,     2,     4,
       4,     0,     1,     0,     1,     1,     3,     2,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     3,     4,     0,
       2,     1,     1,     2,     1,     1,     1,     1,     1,     1,
       1,     1,     2,     2,     3,     5,     2,     3,     1,     1,
       1,     1,     1,     2,     2,     5,     7,     7,     1,     1,
       1,     0,     6,     0,     9,     1,     1,     1,     1,     0,
       8,     5,     5,     2,     3,     2,     4,     0,     1,     1,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     2,     2,
       2,     3,     1,     1,     1,     1,     1,     1
};

/* YYDEFACT[STATE-NAME] -- Default rule to reduce with in state
   STATE-NUM when YYTABLE doesn't specify something else to do.  Zero
   means the default is an error.  */
static const yytype_uint8 yydefact[] =
{
       3,     0,     7,     1,     0,     4,    11,     0,     0,    12,
       8,    13,     0,     5,     6,    19,    20,    21,    22,    23,
      24,    25,    26,     0,    14,    15,     0,    18,     0,     0,
       0,    17,     0,    29,     9,    16,    10,     0,     0,     0,
       0,     0,    69,     0,     0,     0,     0,     0,    41,    27,
       0,    40,    30,    31,    32,     0,     0,    34,    35,    58,
      59,    60,    36,    37,    38,    39,     0,    43,    28,     0,
       0,     0,     0,   103,   104,   105,   106,   107,     0,    73,
       0,     0,     0,   102,     0,    42,     0,     0,    53,    54,
      49,    50,    51,    52,    77,    48,     0,     0,    46,    33,
      75,     0,     0,     0,    65,    66,     0,     0,    98,     0,
      99,   100,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    74,
       0,     0,     0,    78,    79,    47,    44,     0,     0,    61,
       0,     0,   101,    81,    82,    88,    89,    90,    91,    86,
      87,    83,    84,    85,    92,    93,    94,    95,    96,    97,
       0,     0,    76,     0,     0,    55,     0,     0,     0,    71,
      72,    80,    45,     0,    62,     0,    68,    67,     0,     0,
      56,    57,    63,     0,     0,    70,    64
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
      -1,     1,     2,     5,     6,    10,    11,    12,    23,    24,
      25,    26,    27,    34,    37,    52,    53,    54,    55,    96,
      56,    57,    58,    59,   166,    60,   184,   106,   178,    61,
      72,    62,    63,    64,    65,    83,   132,   133,    84
};

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
#define YYPACT_NINF -69
static const yytype_int16 yypact[] =
{
     -69,    15,     9,   -69,    -1,   -69,     3,   -21,   -20,   -69,
     -69,   439,   439,   -69,   -69,   -69,   -69,   -69,   -69,   -69,
     -69,   -69,   -69,   -16,   -22,   -69,    16,   -69,    17,   -13,
     439,   -69,     8,   -69,   -69,   -69,   -69,    67,   -34,    25,
      31,    35,   -69,   -18,    36,    37,    39,    83,   -69,   -69,
      71,   -69,   -69,   -69,   -69,    55,    56,   -69,   -69,   -69,
     -69,   -69,   -69,   -69,   -69,   -69,    57,   -69,   -69,    79,
      79,   151,   -13,    63,   -69,   -69,   -69,   -69,    79,   -69,
      79,    79,    79,   -69,   245,   -69,    87,    79,   -69,   -69,
     -69,   -69,   -69,   -69,    79,   -69,    79,   -41,   -69,   -69,
     -69,   145,   165,    34,   -69,   -69,    79,   105,   -69,   185,
     -69,   -69,    79,    79,    79,    79,    79,    79,    79,    79,
      79,    79,    79,    79,    79,    79,    79,    79,    79,   -69,
      68,   205,    69,    65,   302,   302,   -69,    79,   -13,   -69,
     264,    72,   -69,   318,   333,   391,   391,   122,   122,    49,
      49,   348,   363,   378,   122,   122,   -29,   -29,   -69,   -69,
      73,    76,   -69,    79,   283,   118,   -13,   108,    79,   -69,
     -69,   302,   -69,     5,   -69,   120,   -69,   -69,    81,   225,
     -69,   -69,   -69,    80,   -13,   -69,   -69
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -69,   -69,   -69,   -69,   -69,   -69,   -69,   -69,   -69,   -69,
     110,    -8,   -69,   -37,   -69,   -69,    64,    74,   -25,   -69,
     -24,   -27,   -69,   -69,   -69,   -69,   -69,   -69,   -69,   -69,
     -69,   -69,   -69,   -69,   -69,   107,   -69,   -69,   -68
};

/* YYTABLE[YYPACT[STATE-NUM]].  What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule which
   number is the opposite.  If zero, do what YYDEFACT says.
   If YYTABLE_NINF, syntax error.  */
#define YYTABLE_NINF -3
static const yytype_int16 yytable[] =
{
      51,   101,   102,    -2,    28,    73,    74,    75,    76,    77,
     108,   136,   109,   110,   111,     3,    39,   137,    67,   131,
     127,   128,     7,    68,     9,     8,   134,     4,   135,    50,
      78,    13,    14,    30,    79,   107,    80,    29,   140,    31,
      32,    81,    82,    33,   143,   144,   145,   146,   147,   148,
     149,   150,   151,   152,   153,   154,   155,   156,   157,   158,
     159,    33,    36,    50,    90,    91,    92,    93,    38,   164,
      15,    16,    17,    18,    19,    20,    21,    22,    39,    69,
      40,    41,    42,    43,    44,    70,    45,    46,    85,    71,
      47,    86,    95,    87,    97,   171,   125,   126,   127,   128,
     179,   165,    73,    74,    75,    76,    77,    98,    99,   100,
     130,    88,    89,    90,    91,    92,    93,    94,   141,    48,
     163,   160,   162,    33,    49,   169,   168,    78,   170,   174,
     173,   175,   185,    80,   182,   104,   180,    94,    81,    82,
      35,    95,   176,   177,    66,   105,   181,   186,    88,    89,
      90,    91,    92,    93,    15,    16,    17,    18,    19,    20,
      21,    22,   118,   119,     0,     0,     0,     0,     0,   125,
     126,   127,   128,     0,   103,     0,     0,     0,    95,   112,
     113,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,     0,     0,   138,   112,
     113,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,     0,     0,   139,   112,
     113,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,     0,     0,   142,   112,
     113,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,     0,     0,   161,   112,
     113,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,     0,     0,   183,   112,
     113,   114,   115,   116,   117,   118,   119,   120,   121,   122,
     123,   124,   125,   126,   127,   128,     0,   129,   112,   113,
     114,   115,   116,   117,   118,   119,   120,   121,   122,   123,
     124,   125,   126,   127,   128,     0,   167,   112,   113,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,     0,   172,   112,   113,   114,   115,
     116,   117,   118,   119,   120,   121,   122,   123,   124,   125,
     126,   127,   128,   113,   114,   115,   116,   117,   118,   119,
     120,   121,   122,   123,   124,   125,   126,   127,   128,   114,
     115,   116,   117,   118,   119,   120,   121,   122,   123,   124,
     125,   126,   127,   128,   114,   115,   116,   117,   118,   119,
       0,   121,   122,   123,   124,   125,   126,   127,   128,   114,
     115,   116,   117,   118,   119,     0,     0,   122,   123,   124,
     125,   126,   127,   128,   114,   115,   116,   117,   118,   119,
       0,     0,     0,   123,   124,   125,   126,   127,   128,   116,
     117,   118,   119,     0,     0,     0,   123,   124,   125,   126,
     127,   128,    15,    16,    17,    18,    19,    20,    21,    22
};

static const yytype_int16 yycheck[] =
{
      37,    69,    70,     0,    12,    23,    24,    25,    26,    27,
      78,    52,    80,    81,    82,     0,    11,    58,    52,    87,
      49,    50,    23,    57,    21,    26,    94,    18,    96,    37,
      48,    52,    52,    55,    52,    72,    54,    53,   106,    23,
      23,    59,    60,    56,   112,   113,   114,   115,   116,   117,
     118,   119,   120,   121,   122,   123,   124,   125,   126,   127,
     128,    56,    54,    71,    30,    31,    32,    33,     1,   137,
       3,     4,     5,     6,     7,     8,     9,    10,    11,    54,
      13,    14,    15,    16,    17,    54,    19,    20,    52,    54,
      23,    54,    58,    54,    23,   163,    47,    48,    49,    50,
     168,   138,    23,    24,    25,    26,    27,    52,    52,    52,
      23,    28,    29,    30,    31,    32,    33,    54,    13,    52,
      55,    53,    53,    56,    57,    52,    54,    48,    52,   166,
      12,    23,    52,    54,    53,    71,   173,    54,    59,    60,
      30,    58,   167,   167,    37,    71,   173,   184,    28,    29,
      30,    31,    32,    33,     3,     4,     5,     6,     7,     8,
       9,    10,    40,    41,    -1,    -1,    -1,    -1,    -1,    47,
      48,    49,    50,    -1,    23,    -1,    -1,    -1,    58,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    -1,    -1,    53,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    -1,    -1,    53,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    -1,    -1,    53,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    -1,    -1,    53,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    -1,    -1,    53,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    -1,    52,    34,    35,
      36,    37,    38,    39,    40,    41,    42,    43,    44,    45,
      46,    47,    48,    49,    50,    -1,    52,    34,    35,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    -1,    52,    34,    35,    36,    37,
      38,    39,    40,    41,    42,    43,    44,    45,    46,    47,
      48,    49,    50,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    36,
      37,    38,    39,    40,    41,    42,    43,    44,    45,    46,
      47,    48,    49,    50,    36,    37,    38,    39,    40,    41,
      -1,    43,    44,    45,    46,    47,    48,    49,    50,    36,
      37,    38,    39,    40,    41,    -1,    -1,    44,    45,    46,
      47,    48,    49,    50,    36,    37,    38,    39,    40,    41,
      -1,    -1,    -1,    45,    46,    47,    48,    49,    50,    38,
      39,    40,    41,    -1,    -1,    -1,    45,    46,    47,    48,
      49,    50,     3,     4,     5,     6,     7,     8,     9,    10
};

/* YYSTOS[STATE-NUM] -- The (internal number of the) accessing
   symbol of state STATE-NUM.  */
static const yytype_uint8 yystos[] =
{
       0,    62,    63,     0,    18,    64,    65,    23,    26,    21,
      66,    67,    68,    52,    52,     3,     4,     5,     6,     7,
       8,     9,    10,    69,    70,    71,    72,    73,    72,    53,
      55,    23,    23,    56,    74,    71,    54,    75,     1,    11,
      13,    14,    15,    16,    17,    19,    20,    23,    52,    57,
      72,    74,    76,    77,    78,    79,    81,    82,    83,    84,
      86,    90,    92,    93,    94,    95,    96,    52,    57,    54,
      54,    54,    91,    23,    24,    25,    26,    27,    48,    52,
      54,    59,    60,    96,    99,    52,    54,    54,    28,    29,
      30,    31,    32,    33,    54,    58,    80,    23,    52,    52,
      52,    99,    99,    23,    77,    78,    88,    74,    99,    99,
      99,    99,    34,    35,    36,    37,    38,    39,    40,    41,
      42,    43,    44,    45,    46,    47,    48,    49,    50,    52,
      23,    99,    97,    98,    99,    99,    52,    58,    53,    53,
      99,    13,    53,    99,    99,    99,    99,    99,    99,    99,
      99,    99,    99,    99,    99,    99,    99,    99,    99,    99,
      53,    53,    53,    55,    99,    74,    85,    52,    54,    52,
      52,    99,    52,    12,    74,    23,    79,    81,    89,    99,
      74,    82,    53,    53,    87,    52,    74
};

#define yyerrok		(yyerrstatus = 0)
#define yyclearin	(yychar = YYEMPTY)
#define YYEMPTY		(-2)
#define YYEOF		0

#define YYACCEPT	goto yyacceptlab
#define YYABORT		goto yyabortlab
#define YYERROR		goto yyerrorlab


/* Like YYERROR except do call yyerror.  This remains here temporarily
   to ease the transition to the new meaning of YYERROR, for GCC.
   Once GCC version 2 has supplanted version 1, this can go.  */

#define YYFAIL		goto yyerrlab

#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)					\
do								\
  if (yychar == YYEMPTY && yylen == 1)				\
    {								\
      yychar = (Token);						\
      yylval = (Value);						\
      yytoken = YYTRANSLATE (yychar);				\
      YYPOPSTACK (1);						\
      goto yybackup;						\
    }								\
  else								\
    {								\
      yyerror (YY_("syntax error: cannot back up")); \
      YYERROR;							\
    }								\
while (YYID (0))


#define YYTERROR	1
#define YYERRCODE	256


/* YYLLOC_DEFAULT -- Set CURRENT to span from RHS[1] to RHS[N].
   If N is 0, then set CURRENT to the empty location which ends
   the previous symbol: RHS[0] (always defined).  */

#define YYRHSLOC(Rhs, K) ((Rhs)[K])
#ifndef YYLLOC_DEFAULT
# define YYLLOC_DEFAULT(Current, Rhs, N)				\
    do									\
      if (YYID (N))                                                    \
	{								\
	  (Current).first_line   = YYRHSLOC (Rhs, 1).first_line;	\
	  (Current).first_column = YYRHSLOC (Rhs, 1).first_column;	\
	  (Current).last_line    = YYRHSLOC (Rhs, N).last_line;		\
	  (Current).last_column  = YYRHSLOC (Rhs, N).last_column;	\
	}								\
      else								\
	{								\
	  (Current).first_line   = (Current).last_line   =		\
	    YYRHSLOC (Rhs, 0).last_line;				\
	  (Current).first_column = (Current).last_column =		\
	    YYRHSLOC (Rhs, 0).last_column;				\
	}								\
    while (YYID (0))
#endif


/* YY_LOCATION_PRINT -- Print the location on the stream.
   This macro was not mandated originally: define only if we know
   we won't break user code: when these are the locations we know.  */

#ifndef YY_LOCATION_PRINT
# if YYLTYPE_IS_TRIVIAL
#  define YY_LOCATION_PRINT(File, Loc)			\
     fprintf (File, "%d.%d-%d.%d",			\
	      (Loc).first_line, (Loc).first_column,	\
	      (Loc).last_line,  (Loc).last_column)
# else
#  define YY_LOCATION_PRINT(File, Loc) ((void) 0)
# endif
#endif


/* YYLEX -- calling `yylex' with the right arguments.  */

#ifdef YYLEX_PARAM
# define YYLEX yylex (YYLEX_PARAM)
#else
# define YYLEX yylex ()
#endif

/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)			\
do {						\
  if (yydebug)					\
    YYFPRINTF Args;				\
} while (YYID (0))

# define YY_SYMBOL_PRINT(Title, Type, Value, Location)			  \
do {									  \
  if (yydebug)								  \
    {									  \
      YYFPRINTF (stderr, "%s ", Title);					  \
      yy_symbol_print (stderr,						  \
		  Type, Value); \
      YYFPRINTF (stderr, "\n");						  \
    }									  \
} while (YYID (0))


/*--------------------------------.
| Print this symbol on YYOUTPUT.  |
`--------------------------------*/

/*ARGSUSED*/
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_symbol_value_print (FILE *yyoutput, int yytype, YYSTYPE const * const yyvaluep)
#else
static void
yy_symbol_value_print (yyoutput, yytype, yyvaluep)
    FILE *yyoutput;
    int yytype;
    YYSTYPE const * const yyvaluep;
#endif
{
  if (!yyvaluep)
    return;
# ifdef YYPRINT
  if (yytype < YYNTOKENS)
    YYPRINT (yyoutput, yytoknum[yytype], *yyvaluep);
# else
  YYUSE (yyoutput);
# endif
  switch (yytype)
    {
      default:
	break;
    }
}


/*--------------------------------.
| Print this symbol on YYOUTPUT.  |
`--------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_symbol_print (FILE *yyoutput, int yytype, YYSTYPE const * const yyvaluep)
#else
static void
yy_symbol_print (yyoutput, yytype, yyvaluep)
    FILE *yyoutput;
    int yytype;
    YYSTYPE const * const yyvaluep;
#endif
{
  if (yytype < YYNTOKENS)
    YYFPRINTF (yyoutput, "token %s (", yytname[yytype]);
  else
    YYFPRINTF (yyoutput, "nterm %s (", yytname[yytype]);

  yy_symbol_value_print (yyoutput, yytype, yyvaluep);
  YYFPRINTF (yyoutput, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_stack_print (yytype_int16 *yybottom, yytype_int16 *yytop)
#else
static void
yy_stack_print (yybottom, yytop)
    yytype_int16 *yybottom;
    yytype_int16 *yytop;
#endif
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)				\
do {								\
  if (yydebug)							\
    yy_stack_print ((Bottom), (Top));				\
} while (YYID (0))


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yy_reduce_print (YYSTYPE *yyvsp, int yyrule)
#else
static void
yy_reduce_print (yyvsp, yyrule)
    YYSTYPE *yyvsp;
    int yyrule;
#endif
{
  int yynrhs = yyr2[yyrule];
  int yyi;
  unsigned long int yylno = yyrline[yyrule];
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %lu):\n",
	     yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr, yyrhs[yyprhs[yyrule] + yyi],
		       &(yyvsp[(yyi + 1) - (yynrhs)])
		       		       );
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)		\
do {					\
  if (yydebug)				\
    yy_reduce_print (yyvsp, Rule); \
} while (YYID (0))

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args)
# define YY_SYMBOL_PRINT(Title, Type, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef	YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif



#if YYERROR_VERBOSE

# ifndef yystrlen
#  if defined __GLIBC__ && defined _STRING_H
#   define yystrlen strlen
#  else
/* Return the length of YYSTR.  */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static YYSIZE_T
yystrlen (const char *yystr)
#else
static YYSIZE_T
yystrlen (yystr)
    const char *yystr;
#endif
{
  YYSIZE_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
#  endif
# endif

# ifndef yystpcpy
#  if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#   define yystpcpy stpcpy
#  else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static char *
yystpcpy (char *yydest, const char *yysrc)
#else
static char *
yystpcpy (yydest, yysrc)
    char *yydest;
    const char *yysrc;
#endif
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
#  endif
# endif

# ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYSIZE_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYSIZE_T yyn = 0;
      char const *yyp = yystr;

      for (;;)
	switch (*++yyp)
	  {
	  case '\'':
	  case ',':
	    goto do_not_strip_quotes;

	  case '\\':
	    if (*++yyp != '\\')
	      goto do_not_strip_quotes;
	    /* Fall through.  */
	  default:
	    if (yyres)
	      yyres[yyn] = *yyp;
	    yyn++;
	    break;

	  case '"':
	    if (yyres)
	      yyres[yyn] = '\0';
	    return yyn;
	  }
    do_not_strip_quotes: ;
    }

  if (! yyres)
    return yystrlen (yystr);

  return yystpcpy (yyres, yystr) - yyres;
}
# endif

/* Copy into YYRESULT an error message about the unexpected token
   YYCHAR while in state YYSTATE.  Return the number of bytes copied,
   including the terminating null byte.  If YYRESULT is null, do not
   copy anything; just return the number of bytes that would be
   copied.  As a special case, return 0 if an ordinary "syntax error"
   message will do.  Return YYSIZE_MAXIMUM if overflow occurs during
   size calculation.  */
static YYSIZE_T
yysyntax_error (char *yyresult, int yystate, int yychar)
{
  int yyn = yypact[yystate];

  if (! (YYPACT_NINF < yyn && yyn <= YYLAST))
    return 0;
  else
    {
      int yytype = YYTRANSLATE (yychar);
      YYSIZE_T yysize0 = yytnamerr (0, yytname[yytype]);
      YYSIZE_T yysize = yysize0;
      YYSIZE_T yysize1;
      int yysize_overflow = 0;
      enum { YYERROR_VERBOSE_ARGS_MAXIMUM = 5 };
      char const *yyarg[YYERROR_VERBOSE_ARGS_MAXIMUM];
      int yyx;

# if 0
      /* This is so xgettext sees the translatable formats that are
	 constructed on the fly.  */
      YY_("syntax error, unexpected %s");
      YY_("syntax error, unexpected %s, expecting %s");
      YY_("syntax error, unexpected %s, expecting %s or %s");
      YY_("syntax error, unexpected %s, expecting %s or %s or %s");
      YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s");
# endif
      char *yyfmt;
      char const *yyf;
      static char const yyunexpected[] = "syntax error, unexpected %s";
      static char const yyexpecting[] = ", expecting %s";
      static char const yyor[] = " or %s";
      char yyformat[sizeof yyunexpected
		    + sizeof yyexpecting - 1
		    + ((YYERROR_VERBOSE_ARGS_MAXIMUM - 2)
		       * (sizeof yyor - 1))];
      char const *yyprefix = yyexpecting;

      /* Start YYX at -YYN if negative to avoid negative indexes in
	 YYCHECK.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;

      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yycount = 1;

      yyarg[0] = yytname[yytype];
      yyfmt = yystpcpy (yyformat, yyunexpected);

      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
	if (yycheck[yyx + yyn] == yyx && yyx != YYTERROR)
	  {
	    if (yycount == YYERROR_VERBOSE_ARGS_MAXIMUM)
	      {
		yycount = 1;
		yysize = yysize0;
		yyformat[sizeof yyunexpected - 1] = '\0';
		break;
	      }
	    yyarg[yycount++] = yytname[yyx];
	    yysize1 = yysize + yytnamerr (0, yytname[yyx]);
	    yysize_overflow |= (yysize1 < yysize);
	    yysize = yysize1;
	    yyfmt = yystpcpy (yyfmt, yyprefix);
	    yyprefix = yyor;
	  }

      yyf = YY_(yyformat);
      yysize1 = yysize + yystrlen (yyf);
      yysize_overflow |= (yysize1 < yysize);
      yysize = yysize1;

      if (yysize_overflow)
	return YYSIZE_MAXIMUM;

      if (yyresult)
	{
	  /* Avoid sprintf, as that infringes on the user's name space.
	     Don't have undefined behavior even if the translation
	     produced a string with the wrong number of "%s"s.  */
	  char *yyp = yyresult;
	  int yyi = 0;
	  while ((*yyp = *yyf) != '\0')
	    {
	      if (*yyp == '%' && yyf[1] == 's' && yyi < yycount)
		{
		  yyp += yytnamerr (yyp, yyarg[yyi++]);
		  yyf += 2;
		}
	      else
		{
		  yyp++;
		  yyf++;
		}
	    }
	}
      return yysize;
    }
}
#endif /* YYERROR_VERBOSE */


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

/*ARGSUSED*/
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
static void
yydestruct (const char *yymsg, int yytype, YYSTYPE *yyvaluep)
#else
static void
yydestruct (yymsg, yytype, yyvaluep)
    const char *yymsg;
    int yytype;
    YYSTYPE *yyvaluep;
#endif
{
  YYUSE (yyvaluep);

  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yytype, yyvaluep, yylocationp);

  switch (yytype)
    {

      default:
	break;
    }
}

/* Prevent warnings from -Wmissing-prototypes.  */
#ifdef YYPARSE_PARAM
#if defined __STDC__ || defined __cplusplus
int yyparse (void *YYPARSE_PARAM);
#else
int yyparse ();
#endif
#else /* ! YYPARSE_PARAM */
#if defined __STDC__ || defined __cplusplus
int yyparse (void);
#else
int yyparse ();
#endif
#endif /* ! YYPARSE_PARAM */


/* The lookahead symbol.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;

/* Number of syntax errors so far.  */
int yynerrs;



/*-------------------------.
| yyparse or yypush_parse.  |
`-------------------------*/

#ifdef YYPARSE_PARAM
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
int
yyparse (void *YYPARSE_PARAM)
#else
int
yyparse (YYPARSE_PARAM)
    void *YYPARSE_PARAM;
#endif
#else /* ! YYPARSE_PARAM */
#if (defined __STDC__ || defined __C99__FUNC__ \
     || defined __cplusplus || defined _MSC_VER)
int
yyparse (void)
#else
int
yyparse ()

#endif
#endif
{


    int yystate;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus;

    /* The stacks and their tools:
       `yyss': related to states.
       `yyvs': related to semantic values.

       Refer to the stacks thru separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* The state stack.  */
    yytype_int16 yyssa[YYINITDEPTH];
    yytype_int16 *yyss;
    yytype_int16 *yyssp;

    /* The semantic value stack.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs;
    YYSTYPE *yyvsp;

    YYSIZE_T yystacksize;

  int yyn;
  int yyresult;
  /* Lookahead token as an internal (translated) token number.  */
  int yytoken;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;

#if YYERROR_VERBOSE
  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYSIZE_T yymsg_alloc = sizeof yymsgbuf;
#endif

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  yytoken = 0;
  yyss = yyssa;
  yyvs = yyvsa;
  yystacksize = YYINITDEPTH;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yystate = 0;
  yyerrstatus = 0;
  yynerrs = 0;
  yychar = YYEMPTY; /* Cause a token to be read.  */

  /* Initialize stack pointers.
     Waste one element of value and location stack
     so that they stay on the same level as the state stack.
     The wasted elements are never initialized.  */
  yyssp = yyss;
  yyvsp = yyvs;

  goto yysetstate;

/*------------------------------------------------------------.
| yynewstate -- Push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
 yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;

 yysetstate:
  *yyssp = yystate;

  if (yyss + yystacksize - 1 <= yyssp)
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYSIZE_T yysize = yyssp - yyss + 1;

#ifdef yyoverflow
      {
	/* Give user a chance to reallocate the stack.  Use copies of
	   these so that the &'s don't force the real ones into
	   memory.  */
	YYSTYPE *yyvs1 = yyvs;
	yytype_int16 *yyss1 = yyss;

	/* Each stack pointer address is followed by the size of the
	   data in use in that stack, in bytes.  This used to be a
	   conditional around just the two extra args, but that might
	   be undefined if yyoverflow is a macro.  */
	yyoverflow (YY_("memory exhausted"),
		    &yyss1, yysize * sizeof (*yyssp),
		    &yyvs1, yysize * sizeof (*yyvsp),
		    &yystacksize);

	yyss = yyss1;
	yyvs = yyvs1;
      }
#else /* no yyoverflow */
# ifndef YYSTACK_RELOCATE
      goto yyexhaustedlab;
# else
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
	goto yyexhaustedlab;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
	yystacksize = YYMAXDEPTH;

      {
	yytype_int16 *yyss1 = yyss;
	union yyalloc *yyptr =
	  (union yyalloc *) YYSTACK_ALLOC (YYSTACK_BYTES (yystacksize));
	if (! yyptr)
	  goto yyexhaustedlab;
	YYSTACK_RELOCATE (yyss_alloc, yyss);
	YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
	if (yyss1 != yyssa)
	  YYSTACK_FREE (yyss1);
      }
# endif
#endif /* no yyoverflow */

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YYDPRINTF ((stderr, "Stack size increased to %lu\n",
		  (unsigned long int) yystacksize));

      if (yyss + yystacksize - 1 <= yyssp)
	YYABORT;
    }

  YYDPRINTF ((stderr, "Entering state %d\n", yystate));

  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;

/*-----------.
| yybackup.  |
`-----------*/
yybackup:

  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yyn == YYPACT_NINF)
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either YYEMPTY or YYEOF or a valid lookahead symbol.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token: "));
      yychar = YYLEX;
    }

  if (yychar <= YYEOF)
    {
      yychar = yytoken = YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yyn == 0 || yyn == YYTABLE_NINF)
	goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);

  /* Discard the shifted token.  */
  yychar = YYEMPTY;

  yystate = yyn;
  *++yyvsp = yylval;

  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- Do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     `$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
        case 2:

/* Line 1455 of yacc.c  */
#line 246 "trab_1.y"
    {
        (yyval.no) = no_regra("PROGRAMA", 1, 2, (yyvsp[(1) - (2)].no), (yyvsp[(2) - (2)].no));
        raiz_arvore = (yyval.no);
      ;}
    break;

  case 3:

/* Line 1455 of yacc.c  */
#line 253 "trab_1.y"
    { (yyval.no) = no_criar("IMPORTS", 1); ;}
    break;

  case 4:

/* Line 1455 of yacc.c  */
#line 254 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (2)].no); no_add_filho((yyval.no), (yyvsp[(2) - (2)].no)); ;}
    break;

  case 5:

/* Line 1455 of yacc.c  */
#line 260 "trab_1.y"
    { (yyval.no) = no_regra("DECLARACAO_BIBLIOTECA", (yyvsp[(1) - (3)].tok).linha, 1, folha((yyvsp[(2) - (3)].tok))); ;}
    break;

  case 6:

/* Line 1455 of yacc.c  */
#line 262 "trab_1.y"
    { (yyval.no) = no_regra("DECLARACAO_BIBLIOTECA", (yyvsp[(1) - (3)].tok).linha, 1, folha((yyvsp[(2) - (3)].tok))); ;}
    break;

  case 7:

/* Line 1455 of yacc.c  */
#line 266 "trab_1.y"
    { (yyval.no) = no_criar("FUNCOES", 1); ;}
    break;

  case 8:

/* Line 1455 of yacc.c  */
#line 267 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (2)].no); no_add_filho((yyval.no), (yyvsp[(2) - (2)].no)); ;}
    break;

  case 9:

/* Line 1455 of yacc.c  */
#line 273 "trab_1.y"
    {
        (yyval.no) = (yyvsp[(1) - (4)].no);
        no_add_filho((yyval.no), (yyvsp[(2) - (4)].no));
        no_add_filho((yyval.no), (yyvsp[(4) - (4)].no));
        finalizar_funcao((yyvsp[(4) - (4)].no)->linha);
      ;}
    break;

  case 10:

/* Line 1455 of yacc.c  */
#line 288 "trab_1.y"
    {
        NoAST *no = no_rotulado("DECLARACAO_FUNCAO", (yyvsp[(3) - (4)].tok).lexema, (yyvsp[(3) - (4)].tok).linha);

        no_set_tipo(no, (yyvsp[(2) - (4)].no)->tipo);
        no_add_filho(no, (yyvsp[(1) - (4)].no));
        no_add_filho(no, (yyvsp[(2) - (4)].no));

        if (tabela_simbolos_declarar((yyvsp[(3) - (4)].tok).lexema, (yyvsp[(2) - (4)].no)->tipo, CAT_FUNCAO, (yyvsp[(3) - (4)].tok).linha) == NULL) {
            Simbolo *existente = tabela_simbolos_buscar((yyvsp[(3) - (4)].tok).lexema);
            semantica_erro((yyvsp[(3) - (4)].tok).linha, "Redeclaracao de funcao",
                           "'%s' ja foi declarado na linha %d",
                           (yyvsp[(3) - (4)].tok).lexema, existente ? existente->linha_decl : 0);
        }

        strncpy(funcao_atual, (yyvsp[(3) - (4)].tok).lexema, sizeof(funcao_atual) - 1);
        funcao_atual[sizeof(funcao_atual) - 1] = '\0';
        strncpy(tipo_retorno_atual, (yyvsp[(2) - (4)].no)->tipo, sizeof(tipo_retorno_atual) - 1);
        tipo_retorno_atual[sizeof(tipo_retorno_atual) - 1] = '\0';
        funcao_tem_retorno = 0;
        tabela_simbolos_abrir_escopo((yyvsp[(3) - (4)].tok).lexema);

        (yyval.no) = no;
      ;}
    break;

  case 11:

/* Line 1455 of yacc.c  */
#line 314 "trab_1.y"
    { (yyval.no) = NULL; ;}
    break;

  case 12:

/* Line 1455 of yacc.c  */
#line 315 "trab_1.y"
    { (yyval.no) = folha((yyvsp[(1) - (1)].tok)); ;}
    break;

  case 13:

/* Line 1455 of yacc.c  */
#line 319 "trab_1.y"
    { (yyval.no) = no_criar("LISTA_PARAMETROS", 0); ;}
    break;

  case 14:

/* Line 1455 of yacc.c  */
#line 320 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 15:

/* Line 1455 of yacc.c  */
#line 326 "trab_1.y"
    { (yyval.no) = no_regra("LISTA_PARAMETROS", (yyvsp[(1) - (1)].no)->linha, 1, (yyvsp[(1) - (1)].no)); ;}
    break;

  case 16:

/* Line 1455 of yacc.c  */
#line 328 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (3)].no); no_add_filho((yyval.no), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 17:

/* Line 1455 of yacc.c  */
#line 335 "trab_1.y"
    {
        (yyval.no) = no_rotulado("PARAMETRO", (yyvsp[(2) - (2)].tok).lexema, (yyvsp[(2) - (2)].tok).linha);
        no_set_tipo((yyval.no), (yyvsp[(1) - (2)].no)->tipo);
        no_add_filho((yyval.no), (yyvsp[(1) - (2)].no));

        if (tabela_simbolos_declarar((yyvsp[(2) - (2)].tok).lexema, (yyvsp[(1) - (2)].no)->tipo, CAT_PARAMETRO, (yyvsp[(2) - (2)].tok).linha) == NULL) {
            semantica_erro((yyvsp[(2) - (2)].tok).linha, "Redeclaracao de parametro",
                           "o parametro '%s' aparece duas vezes na funcao '%s'",
                           (yyvsp[(2) - (2)].tok).lexema, funcao_atual);
        }
        if (strcmp((yyvsp[(1) - (2)].no)->tipo, "void") == 0) {
            semantica_erro((yyvsp[(2) - (2)].tok).linha, "Tipo invalido em parametro",
                           "o parametro '%s' nao pode ser do tipo void", (yyvsp[(2) - (2)].tok).lexema);
        }
        tabela_simbolos_add_parametro(funcao_atual, (yyvsp[(1) - (2)].no)->tipo);
      ;}
    break;

  case 18:

/* Line 1455 of yacc.c  */
#line 356 "trab_1.y"
    {
        (yyval.no) = no_criar((yyvsp[(1) - (1)].tok).lexema, (yyvsp[(1) - (1)].tok).linha);
        no_set_tipo((yyval.no), (yyvsp[(1) - (1)].tok).lexema);
      ;}
    break;

  case 19:

/* Line 1455 of yacc.c  */
#line 363 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 20:

/* Line 1455 of yacc.c  */
#line 364 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 21:

/* Line 1455 of yacc.c  */
#line 365 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 22:

/* Line 1455 of yacc.c  */
#line 366 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 23:

/* Line 1455 of yacc.c  */
#line 367 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 24:

/* Line 1455 of yacc.c  */
#line 368 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 25:

/* Line 1455 of yacc.c  */
#line 369 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 26:

/* Line 1455 of yacc.c  */
#line 370 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 27:

/* Line 1455 of yacc.c  */
#line 376 "trab_1.y"
    { (yyval.no) = (yyvsp[(2) - (3)].no); ;}
    break;

  case 28:

/* Line 1455 of yacc.c  */
#line 379 "trab_1.y"
    { (yyval.no) = (yyvsp[(2) - (4)].no); no_add_filho((yyval.no), no_criar("COMANDO_COM_ERRO", linha_token)); ;}
    break;

  case 29:

/* Line 1455 of yacc.c  */
#line 383 "trab_1.y"
    { (yyval.no) = no_criar("BLOCO", linha_token); ;}
    break;

  case 30:

/* Line 1455 of yacc.c  */
#line 384 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (2)].no); no_add_filho((yyval.no), (yyvsp[(2) - (2)].no)); ;}
    break;

  case 31:

/* Line 1455 of yacc.c  */
#line 389 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 32:

/* Line 1455 of yacc.c  */
#line 390 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 33:

/* Line 1455 of yacc.c  */
#line 391 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (2)].no); ;}
    break;

  case 34:

/* Line 1455 of yacc.c  */
#line 392 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 35:

/* Line 1455 of yacc.c  */
#line 393 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 36:

/* Line 1455 of yacc.c  */
#line 394 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 37:

/* Line 1455 of yacc.c  */
#line 395 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 38:

/* Line 1455 of yacc.c  */
#line 396 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 39:

/* Line 1455 of yacc.c  */
#line 397 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 40:

/* Line 1455 of yacc.c  */
#line 398 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 41:

/* Line 1455 of yacc.c  */
#line 399 "trab_1.y"
    { (yyval.no) = no_criar("COMANDO_VAZIO", linha_token); ;}
    break;

  case 42:

/* Line 1455 of yacc.c  */
#line 401 "trab_1.y"
    {
        (yyval.no) = no_criar("COMANDO_BREAK", (yyvsp[(1) - (2)].tok).linha);
        if (profundidade_laco == 0) {
            semantica_erro((yyvsp[(1) - (2)].tok).linha, "Comando break fora de laco",
                           "'break' so pode aparecer dentro de while, for ou do-while");
        }
      ;}
    break;

  case 43:

/* Line 1455 of yacc.c  */
#line 409 "trab_1.y"
    { (yyval.no) = no_criar("COMANDO_COM_ERRO", linha_token); ;}
    break;

  case 44:

/* Line 1455 of yacc.c  */
#line 416 "trab_1.y"
    {
        (yyval.no) = no_rotulado("DECLARACAO_VARIAVEL", (yyvsp[(2) - (3)].tok).lexema, (yyvsp[(2) - (3)].tok).linha);
        no_set_tipo((yyval.no), (yyvsp[(1) - (3)].no)->tipo);
        no_add_filho((yyval.no), (yyvsp[(1) - (3)].no));

        if (strcmp((yyvsp[(1) - (3)].no)->tipo, "void") == 0) {
            semantica_erro((yyvsp[(2) - (3)].tok).linha, "Tipo invalido em declaracao",
                           "a variavel '%s' nao pode ser do tipo void", (yyvsp[(2) - (3)].tok).lexema);
        }
        if (tabela_simbolos_declarar((yyvsp[(2) - (3)].tok).lexema, (yyvsp[(1) - (3)].no)->tipo, CAT_VARIAVEL, (yyvsp[(2) - (3)].tok).linha) == NULL) {
            Simbolo *existente = tabela_simbolos_buscar_escopo_atual((yyvsp[(2) - (3)].tok).lexema);
            semantica_erro((yyvsp[(2) - (3)].tok).linha, "Redeclaracao de variavel",
                           "'%s' ja foi declarado na linha %d",
                           (yyvsp[(2) - (3)].tok).lexema, existente ? existente->linha_decl : 0);
        }
      ;}
    break;

  case 45:

/* Line 1455 of yacc.c  */
#line 433 "trab_1.y"
    {
        (yyval.no) = no_rotulado("DECLARACAO_VARIAVEL", (yyvsp[(2) - (5)].tok).lexema, (yyvsp[(2) - (5)].tok).linha);
        no_set_tipo((yyval.no), (yyvsp[(1) - (5)].no)->tipo);
        no_add_filho((yyval.no), (yyvsp[(1) - (5)].no));
        no_add_filho((yyval.no), (yyvsp[(4) - (5)].no));

        if (strcmp((yyvsp[(1) - (5)].no)->tipo, "void") == 0) {
            semantica_erro((yyvsp[(2) - (5)].tok).linha, "Tipo invalido em declaracao",
                           "a variavel '%s' nao pode ser do tipo void", (yyvsp[(2) - (5)].tok).lexema);
        }
        if (tabela_simbolos_declarar((yyvsp[(2) - (5)].tok).lexema, (yyvsp[(1) - (5)].no)->tipo, CAT_VARIAVEL, (yyvsp[(2) - (5)].tok).linha) == NULL) {
            Simbolo *existente = tabela_simbolos_buscar_escopo_atual((yyvsp[(2) - (5)].tok).lexema);
            semantica_erro((yyvsp[(2) - (5)].tok).linha, "Redeclaracao de variavel",
                           "'%s' ja foi declarado na linha %d",
                           (yyvsp[(2) - (5)].tok).lexema, existente ? existente->linha_decl : 0);
        }
        verificar_atribuicao((yyvsp[(1) - (5)].no)->tipo, (yyvsp[(4) - (5)].no)->tipo, (yyvsp[(2) - (5)].tok).lexema, (yyvsp[(2) - (5)].tok).linha);
        tabela_simbolos_marcar_inicializada((yyvsp[(2) - (5)].tok).lexema);
      ;}
    break;

  case 46:

/* Line 1455 of yacc.c  */
#line 456 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (2)].no); ;}
    break;

  case 47:

/* Line 1455 of yacc.c  */
#line 461 "trab_1.y"
    {
        Simbolo *destino = tabela_simbolos_buscar((yyvsp[(1) - (3)].tok).lexema);
        const char *tipo_destino = "indefinido";

        (yyval.no) = no_rotulado("ATRIBUICAO", (yyvsp[(2) - (3)].tok).lexema, (yyvsp[(1) - (3)].tok).linha);
        no_add_filho((yyval.no), folha((yyvsp[(1) - (3)].tok)));
        no_add_filho((yyval.no), (yyvsp[(3) - (3)].no));

        if (!destino) {
            semantica_erro((yyvsp[(1) - (3)].tok).linha, "Variavel nao declarada",
                           "identificador '%s' usado sem declaracao previa", (yyvsp[(1) - (3)].tok).lexema);
        } else if (destino->categoria == CAT_FUNCAO) {
            semantica_erro((yyvsp[(1) - (3)].tok).linha, "Destino invalido em atribuicao",
                           "'%s' e uma funcao e nao pode receber um valor", (yyvsp[(1) - (3)].tok).lexema);
        } else {
            tipo_destino = destino->tipo;
            destino->ocorrencias++;

            /* "+=", "-=", "*=" e "/=" leem a variavel antes de escrever nela */
            if (strcmp((yyvsp[(2) - (3)].tok).lexema, "=") != 0 && !destino->inicializada && !destino->avisado) {
                semantica_erro((yyvsp[(1) - (3)].tok).linha, "Variavel nao inicializada",
                               "'%s' e usado no operador '%s' antes de receber um valor",
                               (yyvsp[(1) - (3)].tok).lexema, (yyvsp[(2) - (3)].tok).lexema);
                destino->avisado = 1;
            }
            verificar_atribuicao(tipo_destino, (yyvsp[(3) - (3)].no)->tipo, (yyvsp[(1) - (3)].tok).lexema, (yyvsp[(1) - (3)].tok).linha);
            destino->inicializada = 1;
        }
        no_set_tipo((yyval.no), tipo_destino);
      ;}
    break;

  case 48:

/* Line 1455 of yacc.c  */
#line 494 "trab_1.y"
    { strcpy((yyval.tok).lexema, "="); (yyval.tok).linha = linha_token; (yyval.tok).coluna = 0; ;}
    break;

  case 49:

/* Line 1455 of yacc.c  */
#line 495 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 50:

/* Line 1455 of yacc.c  */
#line 496 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 51:

/* Line 1455 of yacc.c  */
#line 497 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 52:

/* Line 1455 of yacc.c  */
#line 498 "trab_1.y"
    { (yyval.tok) = (yyvsp[(1) - (1)].tok); ;}
    break;

  case 53:

/* Line 1455 of yacc.c  */
#line 504 "trab_1.y"
    {
        (yyval.no) = no_rotulado("INCREMENTO", "++", (yyvsp[(1) - (2)].tok).linha);
        no_add_filho((yyval.no), folha((yyvsp[(1) - (2)].tok)));
        no_set_tipo((yyval.no), semantica_tipo_operacao("aritmetica",
                        usar_identificador((yyvsp[(1) - (2)].tok).lexema, (yyvsp[(1) - (2)].tok).linha), "++", "int", (yyvsp[(1) - (2)].tok).linha));
      ;}
    break;

  case 54:

/* Line 1455 of yacc.c  */
#line 511 "trab_1.y"
    {
        (yyval.no) = no_rotulado("INCREMENTO", "--", (yyvsp[(1) - (2)].tok).linha);
        no_add_filho((yyval.no), folha((yyvsp[(1) - (2)].tok)));
        no_set_tipo((yyval.no), semantica_tipo_operacao("aritmetica",
                        usar_identificador((yyvsp[(1) - (2)].tok).lexema, (yyvsp[(1) - (2)].tok).linha), "--", "int", (yyvsp[(1) - (2)].tok).linha));
      ;}
    break;

  case 55:

/* Line 1455 of yacc.c  */
#line 522 "trab_1.y"
    {
        (yyval.no) = no_regra("CONDICIONAL_IF", (yyvsp[(1) - (5)].tok).linha, 2, (yyvsp[(3) - (5)].no), (yyvsp[(5) - (5)].no));
        verificar_condicao((yyvsp[(3) - (5)].no), "if");
      ;}
    break;

  case 56:

/* Line 1455 of yacc.c  */
#line 527 "trab_1.y"
    {
        (yyval.no) = no_regra("CONDICIONAL_IF_ELSE", (yyvsp[(1) - (7)].tok).linha, 3, (yyvsp[(3) - (7)].no), (yyvsp[(5) - (7)].no), (yyvsp[(7) - (7)].no));
        verificar_condicao((yyvsp[(3) - (7)].no), "if");
      ;}
    break;

  case 57:

/* Line 1455 of yacc.c  */
#line 532 "trab_1.y"
    {
        (yyval.no) = no_regra("CONDICIONAL_IF_ELSE", (yyvsp[(1) - (7)].tok).linha, 3, (yyvsp[(3) - (7)].no), (yyvsp[(5) - (7)].no), (yyvsp[(7) - (7)].no));
        verificar_condicao((yyvsp[(3) - (7)].no), "if");
      ;}
    break;

  case 58:

/* Line 1455 of yacc.c  */
#line 540 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 59:

/* Line 1455 of yacc.c  */
#line 541 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 60:

/* Line 1455 of yacc.c  */
#line 542 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 61:

/* Line 1455 of yacc.c  */
#line 550 "trab_1.y"
    { profundidade_laco++; ;}
    break;

  case 62:

/* Line 1455 of yacc.c  */
#line 551 "trab_1.y"
    {
        (yyval.no) = no_regra("LACO_WHILE", (yyvsp[(1) - (6)].tok).linha, 2, (yyvsp[(3) - (6)].no), (yyvsp[(6) - (6)].no));
        verificar_condicao((yyvsp[(3) - (6)].no), "while");
        profundidade_laco--;
      ;}
    break;

  case 63:

/* Line 1455 of yacc.c  */
#line 560 "trab_1.y"
    { profundidade_laco++; ;}
    break;

  case 64:

/* Line 1455 of yacc.c  */
#line 561 "trab_1.y"
    {
        (yyval.no) = no_regra("LACO_FOR", (yyvsp[(1) - (9)].tok).linha, 4, (yyvsp[(3) - (9)].no), (yyvsp[(4) - (9)].no), (yyvsp[(6) - (9)].no), (yyvsp[(9) - (9)].no));
        verificar_condicao((yyvsp[(4) - (9)].no), "for");
        profundidade_laco--;
      ;}
    break;

  case 65:

/* Line 1455 of yacc.c  */
#line 569 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 66:

/* Line 1455 of yacc.c  */
#line 570 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 67:

/* Line 1455 of yacc.c  */
#line 574 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 68:

/* Line 1455 of yacc.c  */
#line 575 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 69:

/* Line 1455 of yacc.c  */
#line 580 "trab_1.y"
    { profundidade_laco++; ;}
    break;

  case 70:

/* Line 1455 of yacc.c  */
#line 581 "trab_1.y"
    {
        (yyval.no) = no_regra("LACO_DO_WHILE", (yyvsp[(1) - (8)].tok).linha, 2, (yyvsp[(3) - (8)].no), (yyvsp[(6) - (8)].no));
        verificar_condicao((yyvsp[(6) - (8)].no), "do-while");
        profundidade_laco--;
      ;}
    break;

  case 71:

/* Line 1455 of yacc.c  */
#line 592 "trab_1.y"
    {
        Simbolo *destino = tabela_simbolos_buscar((yyvsp[(3) - (5)].tok).lexema);

        (yyval.no) = no_regra("COMANDO_LEITURA", (yyvsp[(1) - (5)].tok).linha, 1, folha((yyvsp[(3) - (5)].tok)));

        if (!destino || destino->categoria == CAT_FUNCAO) {
            semantica_erro((yyvsp[(3) - (5)].tok).linha, "Variavel nao declarada",
                           "'%s' nao e uma variavel valida para leitura", (yyvsp[(3) - (5)].tok).lexema);
            no_set_tipo((yyval.no), "indefinido");
        } else {
            destino->ocorrencias++;
            destino->inicializada = 1;
            no_set_tipo((yyval.no), destino->tipo);
        }
      ;}
    break;

  case 72:

/* Line 1455 of yacc.c  */
#line 612 "trab_1.y"
    {
        (yyval.no) = no_regra("COMANDO_ESCRITA", (yyvsp[(1) - (5)].tok).linha, 1, (yyvsp[(3) - (5)].no));
        no_set_tipo((yyval.no), (yyvsp[(3) - (5)].no)->tipo);
        if (strcmp((yyvsp[(3) - (5)].no)->tipo, "void") == 0) {
            semantica_erro((yyvsp[(1) - (5)].tok).linha, "Argumento invalido em write",
                           "nao e possivel escrever um valor do tipo void");
        }
      ;}
    break;

  case 73:

/* Line 1455 of yacc.c  */
#line 627 "trab_1.y"
    {
        (yyval.no) = no_criar("COMANDO_RETORNO", (yyvsp[(1) - (2)].tok).linha);
        no_set_tipo((yyval.no), "void");
        funcao_tem_retorno = 1;

        if (funcao_atual[0] && tipo_retorno_atual[0] &&
            strcmp(tipo_retorno_atual, "void") != 0 &&
            strcmp(tipo_retorno_atual, "indefinido") != 0) {
            semantica_erro((yyvsp[(1) - (2)].tok).linha, "Tipo de retorno incompativel",
                           "funcao '%s' deve retornar um valor do tipo '%s'",
                           funcao_atual, tipo_retorno_atual);
        }
      ;}
    break;

  case 74:

/* Line 1455 of yacc.c  */
#line 641 "trab_1.y"
    {
        (yyval.no) = no_regra("COMANDO_RETORNO", (yyvsp[(1) - (3)].tok).linha, 1, (yyvsp[(2) - (3)].no));
        no_set_tipo((yyval.no), (yyvsp[(2) - (3)].no)->tipo);
        funcao_tem_retorno = 1;

        if (funcao_atual[0]) {
            if (strcmp(tipo_retorno_atual, "void") == 0) {
                semantica_erro((yyvsp[(1) - (3)].tok).linha, "Tipo de retorno incompativel",
                               "funcao '%s' e do tipo void e nao pode retornar um valor",
                               funcao_atual);
            } else if (!semantica_tipos_compativeis(tipo_retorno_atual, (yyvsp[(2) - (3)].no)->tipo)) {
                semantica_erro((yyvsp[(1) - (3)].tok).linha, "Tipo de retorno incompativel",
                               "funcao '%s' deve retornar '%s', mas a expressao e do tipo '%s'",
                               funcao_atual, tipo_retorno_atual, (yyvsp[(2) - (3)].no)->tipo);
            }
        }
      ;}
    break;

  case 75:

/* Line 1455 of yacc.c  */
#line 661 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (2)].no); ;}
    break;

  case 76:

/* Line 1455 of yacc.c  */
#line 669 "trab_1.y"
    {
        Simbolo *f = tabela_simbolos_buscar((yyvsp[(1) - (4)].tok).lexema);

        (yyval.no) = no_rotulado("CHAMADA_FUNCAO", (yyvsp[(1) - (4)].tok).lexema, (yyvsp[(1) - (4)].tok).linha);
        no_add_filho((yyval.no), (yyvsp[(3) - (4)].no));
        no_set_tipo((yyval.no), "indefinido");

        if (!f) {
            semantica_erro((yyvsp[(1) - (4)].tok).linha, "Funcao nao declarada",
                           "funcao '%s' nao foi declarada", (yyvsp[(1) - (4)].tok).lexema);
        } else if (f->categoria != CAT_FUNCAO) {
            semantica_erro((yyvsp[(1) - (4)].tok).linha, "Identificador nao e funcao",
                           "'%s' foi declarado como variavel do tipo '%s' e nao pode ser chamado",
                           (yyvsp[(1) - (4)].tok).lexema, f->tipo);
        } else {
            f->ocorrencias++;
            no_set_tipo((yyval.no), f->tipo);

            if (f->n_parametros != (yyvsp[(3) - (4)].no)->n_filhos) {
                semantica_erro((yyvsp[(1) - (4)].tok).linha, "Numero de argumentos incompativel",
                               "funcao '%s' espera %d argumento(s), mas recebeu %d",
                               (yyvsp[(1) - (4)].tok).lexema, f->n_parametros, (yyvsp[(3) - (4)].no)->n_filhos);
            } else {
                int i;
                for (i = 0; i < (yyvsp[(3) - (4)].no)->n_filhos; i++) {
                    if (!semantica_tipos_compativeis(f->tipos_parametros[i], (yyvsp[(3) - (4)].no)->filhos[i]->tipo)) {
                        semantica_erro((yyvsp[(1) - (4)].tok).linha, "Tipo de argumento incompativel",
                                       "argumento %d de '%s' espera tipo '%s', mas recebeu '%s'",
                                       i + 1, (yyvsp[(1) - (4)].tok).lexema, f->tipos_parametros[i],
                                       (yyvsp[(3) - (4)].no)->filhos[i]->tipo);
                    }
                }
            }
        }
      ;}
    break;

  case 77:

/* Line 1455 of yacc.c  */
#line 707 "trab_1.y"
    { (yyval.no) = no_criar("LISTA_ARGUMENTOS", linha_token); ;}
    break;

  case 78:

/* Line 1455 of yacc.c  */
#line 708 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (1)].no); ;}
    break;

  case 79:

/* Line 1455 of yacc.c  */
#line 712 "trab_1.y"
    { (yyval.no) = no_regra("LISTA_ARGUMENTOS", (yyvsp[(1) - (1)].no)->linha, 1, (yyvsp[(1) - (1)].no)); ;}
    break;

  case 80:

/* Line 1455 of yacc.c  */
#line 713 "trab_1.y"
    { (yyval.no) = (yyvsp[(1) - (3)].no); no_add_filho((yyval.no), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 81:

/* Line 1455 of yacc.c  */
#line 720 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_LOGICA", "logica", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 82:

/* Line 1455 of yacc.c  */
#line 721 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_LOGICA", "logica", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 83:

/* Line 1455 of yacc.c  */
#line 722 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_BITWISE", "bitwise", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 84:

/* Line 1455 of yacc.c  */
#line 723 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_BITWISE", "bitwise", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 85:

/* Line 1455 of yacc.c  */
#line 724 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_BITWISE", "bitwise", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 86:

/* Line 1455 of yacc.c  */
#line 725 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_BITWISE", "bitwise", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 87:

/* Line 1455 of yacc.c  */
#line 726 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_BITWISE", "bitwise", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 88:

/* Line 1455 of yacc.c  */
#line 727 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_RELACIONAL", "relacional", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 89:

/* Line 1455 of yacc.c  */
#line 728 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_RELACIONAL", "relacional", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 90:

/* Line 1455 of yacc.c  */
#line 729 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_RELACIONAL", "relacional", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 91:

/* Line 1455 of yacc.c  */
#line 730 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_RELACIONAL", "relacional", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 92:

/* Line 1455 of yacc.c  */
#line 731 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_RELACIONAL", "relacional", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 93:

/* Line 1455 of yacc.c  */
#line 732 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_RELACIONAL", "relacional", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 94:

/* Line 1455 of yacc.c  */
#line 733 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_ARITMETICA", "aritmetica", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 95:

/* Line 1455 of yacc.c  */
#line 734 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_ARITMETICA", "aritmetica", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 96:

/* Line 1455 of yacc.c  */
#line 735 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_ARITMETICA", "aritmetica", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 97:

/* Line 1455 of yacc.c  */
#line 736 "trab_1.y"
    { (yyval.no) = operacao_binaria("OPERACAO_ARITMETICA", "aritmetica", (yyvsp[(1) - (3)].no), (yyvsp[(2) - (3)].tok), (yyvsp[(3) - (3)].no)); ;}
    break;

  case 98:

/* Line 1455 of yacc.c  */
#line 738 "trab_1.y"
    {
        (yyval.no) = no_regra("OPERACAO_UNARIA (-)", (yyvsp[(2) - (2)].no)->linha, 1, (yyvsp[(2) - (2)].no));
        no_set_tipo((yyval.no), semantica_tipo_operacao("aritmetica", "int", "-", (yyvsp[(2) - (2)].no)->tipo, (yyvsp[(2) - (2)].no)->linha));
        if ((yyvsp[(2) - (2)].no)->eh_constante) no_set_constante((yyval.no), -(yyvsp[(2) - (2)].no)->valor);
      ;}
    break;

  case 99:

/* Line 1455 of yacc.c  */
#line 744 "trab_1.y"
    {
        (yyval.no) = no_regra("OPERACAO_UNARIA (!)", (yyvsp[(2) - (2)].no)->linha, 1, (yyvsp[(2) - (2)].no));
        no_set_tipo((yyval.no), "bool");
        if (!semantica_tipo_eh_condicao((yyvsp[(2) - (2)].no)->tipo)) {
            semantica_erro((yyvsp[(2) - (2)].no)->linha, "Tipo incompativel em expressao logica",
                           "operador '!' nao se aplica ao tipo '%s'", (yyvsp[(2) - (2)].no)->tipo);
        }
      ;}
    break;

  case 100:

/* Line 1455 of yacc.c  */
#line 753 "trab_1.y"
    {
        (yyval.no) = no_regra("OPERACAO_UNARIA (~)", (yyvsp[(2) - (2)].no)->linha, 1, (yyvsp[(2) - (2)].no));
        no_set_tipo((yyval.no), semantica_tipo_operacao("bitwise", "int", "~", (yyvsp[(2) - (2)].no)->tipo, (yyvsp[(2) - (2)].no)->linha));
      ;}
    break;

  case 101:

/* Line 1455 of yacc.c  */
#line 758 "trab_1.y"
    { (yyval.no) = (yyvsp[(2) - (3)].no); ;}
    break;

  case 102:

/* Line 1455 of yacc.c  */
#line 760 "trab_1.y"
    {
        (yyval.no) = (yyvsp[(1) - (1)].no);
        if (strcmp((yyvsp[(1) - (1)].no)->tipo, "void") == 0) {
            semantica_erro((yyvsp[(1) - (1)].no)->linha, "Uso de valor void",
                           "o resultado de uma funcao void nao pode ser usado em expressao");
        }
      ;}
    break;

  case 103:

/* Line 1455 of yacc.c  */
#line 768 "trab_1.y"
    {
        (yyval.no) = folha((yyvsp[(1) - (1)].tok));
        no_set_tipo((yyval.no), usar_identificador((yyvsp[(1) - (1)].tok).lexema, (yyvsp[(1) - (1)].tok).linha));
      ;}
    break;

  case 104:

/* Line 1455 of yacc.c  */
#line 773 "trab_1.y"
    {
        (yyval.no) = folha((yyvsp[(1) - (1)].tok));
        no_set_tipo((yyval.no), "int");
        no_set_constante((yyval.no), atof((yyvsp[(1) - (1)].tok).lexema));
      ;}
    break;

  case 105:

/* Line 1455 of yacc.c  */
#line 779 "trab_1.y"
    {
        (yyval.no) = folha((yyvsp[(1) - (1)].tok));
        no_set_tipo((yyval.no), "float");
        no_set_constante((yyval.no), atof((yyvsp[(1) - (1)].tok).lexema));
      ;}
    break;

  case 106:

/* Line 1455 of yacc.c  */
#line 784 "trab_1.y"
    { (yyval.no) = folha((yyvsp[(1) - (1)].tok)); no_set_tipo((yyval.no), "string"); ;}
    break;

  case 107:

/* Line 1455 of yacc.c  */
#line 785 "trab_1.y"
    { (yyval.no) = folha((yyvsp[(1) - (1)].tok)); no_set_tipo((yyval.no), "char");   ;}
    break;



/* Line 1455 of yacc.c  */
#line 2738 "trab_1.tab.c"
      default: break;
    }
  YY_SYMBOL_PRINT ("-> $$ =", yyr1[yyn], &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);

  *++yyvsp = yyval;

  /* Now `shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */

  yyn = yyr1[yyn];

  yystate = yypgoto[yyn - YYNTOKENS] + *yyssp;
  if (0 <= yystate && yystate <= YYLAST && yycheck[yystate] == *yyssp)
    yystate = yytable[yystate];
  else
    yystate = yydefgoto[yyn - YYNTOKENS];

  goto yynewstate;


/*------------------------------------.
| yyerrlab -- here on detecting error |
`------------------------------------*/
yyerrlab:
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
#if ! YYERROR_VERBOSE
      yyerror (YY_("syntax error"));
#else
      {
	YYSIZE_T yysize = yysyntax_error (0, yystate, yychar);
	if (yymsg_alloc < yysize && yymsg_alloc < YYSTACK_ALLOC_MAXIMUM)
	  {
	    YYSIZE_T yyalloc = 2 * yysize;
	    if (! (yysize <= yyalloc && yyalloc <= YYSTACK_ALLOC_MAXIMUM))
	      yyalloc = YYSTACK_ALLOC_MAXIMUM;
	    if (yymsg != yymsgbuf)
	      YYSTACK_FREE (yymsg);
	    yymsg = (char *) YYSTACK_ALLOC (yyalloc);
	    if (yymsg)
	      yymsg_alloc = yyalloc;
	    else
	      {
		yymsg = yymsgbuf;
		yymsg_alloc = sizeof yymsgbuf;
	      }
	  }

	if (0 < yysize && yysize <= yymsg_alloc)
	  {
	    (void) yysyntax_error (yymsg, yystate, yychar);
	    yyerror (yymsg);
	  }
	else
	  {
	    yyerror (YY_("syntax error"));
	    if (yysize != 0)
	      goto yyexhaustedlab;
	  }
      }
#endif
    }



  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
	 error, discard it.  */

      if (yychar <= YYEOF)
	{
	  /* Return failure if at end of input.  */
	  if (yychar == YYEOF)
	    YYABORT;
	}
      else
	{
	  yydestruct ("Error: discarding",
		      yytoken, &yylval);
	  yychar = YYEMPTY;
	}
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:

  /* Pacify compilers like GCC when the user code never invokes
     YYERROR and the label yyerrorlab therefore never appears in user
     code.  */
  if (/*CONSTCOND*/ 0)
     goto yyerrorlab;

  /* Do not reclaim the symbols of the rule which action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;	/* Each real token shifted decrements this.  */

  for (;;)
    {
      yyn = yypact[yystate];
      if (yyn != YYPACT_NINF)
	{
	  yyn += YYTERROR;
	  if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYTERROR)
	    {
	      yyn = yytable[yyn];
	      if (0 < yyn)
		break;
	    }
	}

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
	YYABORT;


      yydestruct ("Error: popping",
		  yystos[yystate], yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  *++yyvsp = yylval;


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", yystos[yyn], yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturn;

/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturn;

#if !defined(yyoverflow) || YYERROR_VERBOSE
/*-------------------------------------------------.
| yyexhaustedlab -- memory exhaustion comes here.  |
`-------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  /* Fall through.  */
#endif

yyreturn:
  if (yychar != YYEMPTY)
     yydestruct ("Cleanup: discarding lookahead",
		 yytoken, &yylval);
  /* Do not reclaim the symbols of the rule which action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
		  yystos[*yyssp], yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
#if YYERROR_VERBOSE
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
#endif
  /* Make sure YYID is used.  */
  return YYID (yyresult);
}



/* Line 1675 of yacc.c  */
#line 788 "trab_1.y"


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

