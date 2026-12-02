
/* A Bison parser, made by GNU Bison 2.4.1.  */

/* Skeleton interface for Bison's Yacc-like parsers in C
   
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

/* Line 1676 of yacc.c  */
#line 159 "trab_1.y"

    InfoToken  tok;   /* atributos lexicos de um terminal */
    NoAST     *no;    /* raiz da subarvore com os atributos sintetizados */



/* Line 1676 of yacc.c  */
#line 101 "trab_1.tab.h"
} YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define yystype YYSTYPE /* obsolescent; will be withdrawn */
# define YYSTYPE_IS_DECLARED 1
#endif

extern YYSTYPE yylval;


