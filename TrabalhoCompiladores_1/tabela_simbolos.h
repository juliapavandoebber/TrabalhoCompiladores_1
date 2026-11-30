#ifndef TABELA_SIMBOLOS_H
#define TABELA_SIMBOLOS_H

#include <stdio.h>

#define MAX_SIMBOLOS 1000
#define MAX_PARAMETROS 16

/* Categoria do identificador: atributo sintetizado pelas regras de declaracao */
typedef enum {
    CAT_VARIAVEL,
    CAT_FUNCAO
} CategoriaSimbolo;

typedef struct {
    char nome[100];
    char tipo[20];                  /* tipo da variavel ou tipo de retorno da funcao */
    CategoriaSimbolo categoria;     /* variavel ou funcao */
    int linha_decl;                 /* linha em que o identificador foi declarado */
    int ocorrencias;                /* quantas vezes o identificador aparece no fonte */
    int n_parametros;                           /* apenas para funcoes */
    char tipos_parametros[MAX_PARAMETROS][20];  /* apenas para funcoes */
} Simbolo;

/* Reinicia a tabela de simbolos (deve ser chamada antes de processar um novo fonte) */
void tabela_simbolos_iniciar(void);

/* Retorna o simbolo com o nome informado, ou NULL se ele nao foi declarado */
Simbolo* tabela_simbolos_buscar(const char *nome);

/* Declara uma variavel/parametro. Retorna 0 se o nome ja existia (redeclaracao) */
int tabela_simbolos_declarar_variavel(const char *nome, const char *tipo, int linha);

/* Declara uma funcao. Retorna 0 se o nome ja existia (redeclaracao) */
int tabela_simbolos_declarar_funcao(const char *nome, const char *tipo_retorno, int linha);

/* Anexa o tipo de mais um parametro a assinatura de uma funcao ja declarada */
void tabela_simbolos_add_parametro(const char *nome_funcao, const char *tipo_param);

/* Contabiliza mais uma ocorrencia (uso) de um identificador ja declarado */
void tabela_simbolos_registrar_uso(const char *nome);

/* Imprime a Tabela 2 (Tabela de Simbolos) no arquivo de saida informado */
void tabela_simbolos_imprimir(FILE *saida);

/* Quantidade de simbolos (identificadores distintos) atualmente na tabela */
int tabela_simbolos_quantidade(void);

#endif
