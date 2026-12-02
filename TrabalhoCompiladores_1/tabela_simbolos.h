#ifndef TABELA_SIMBOLOS_H
#define TABELA_SIMBOLOS_H

#include <stdio.h>

#define MAX_SIMBOLOS   1000
#define MAX_PARAMETROS 16
#define MAX_NOME       64

/* Categoria do identificador: atributo definido pela regra que o declara */
typedef enum {
    CAT_VARIAVEL,
    CAT_PARAMETRO,
    CAT_FUNCAO
} CategoriaSimbolo;

/*
 * Registro da tabela de simbolos. Os campos "tipo", "categoria", "escopo",
 * "inicializada" e "ocorrencias" sao os atributos preenchidos pelas acoes
 * semanticas associadas as regras gramaticais (ver trab_1.y).
 */
typedef struct {
    char   nome[MAX_NOME];
    char   tipo[20];                 /* tipo da variavel ou tipo de retorno da funcao */
    char   escopo[MAX_NOME];         /* "global" ou o nome da funcao que a declarou */
    CategoriaSimbolo categoria;
    int    linha_decl;               /* linha da declaracao */
    int    ocorrencias;              /* quantos usos (fora da declaracao) */
    int    inicializada;             /* 1 quando ja recebeu algum valor */
    int    avisado;                  /* 1 quando o uso sem inicializacao ja foi reportado */
    int    ativo;                    /* 1 enquanto o escopo da declaracao estiver aberto */
    int    n_parametros;                          /* apenas para funcoes */
    char   tipos_parametros[MAX_PARAMETROS][20];  /* assinatura da funcao */
} Simbolo;

/* Reinicia a tabela (chamada antes de processar um novo fonte) */
void tabela_simbolos_iniciar(void);

/* Abre/fecha o escopo de uma funcao. Ao fechar, os simbolos locais deixam de
 * ser visiveis, mas permanecem na tabela para a impressao final. */
void tabela_simbolos_abrir_escopo(const char *nome_funcao);
void tabela_simbolos_fechar_escopo(void);
const char* tabela_simbolos_escopo_atual(void);

/* Busca um identificador visivel: primeiro no escopo atual, depois no global */
Simbolo* tabela_simbolos_buscar(const char *nome);

/* Busca restrita ao escopo corrente (usada para detectar redeclaracao) */
Simbolo* tabela_simbolos_buscar_escopo_atual(const char *nome);

/* Insere um identificador. Retorna NULL se ele ja existir no mesmo escopo. */
Simbolo* tabela_simbolos_declarar(const char *nome, const char *tipo,
                                  CategoriaSimbolo categoria, int linha);

/* Acrescenta o tipo de mais um parametro a assinatura de uma funcao */
void tabela_simbolos_add_parametro(const char *nome_funcao, const char *tipo_param);

/* Contabiliza mais um uso de um identificador ja declarado */
void tabela_simbolos_registrar_uso(const char *nome);

/* Marca que o identificador recebeu um valor (atribuicao, inicializacao ou read) */
void tabela_simbolos_marcar_inicializada(const char *nome);

/* Imprime a Tabela 2 (Tabela de Simbolos) com todos os atributos */
void tabela_simbolos_imprimir(FILE *saida);

/* Percorre a tabela procurando identificadores declarados e nunca usados.
 * Retorna quantos foram encontrados e grava os avisos atraves da semantica. */
int tabela_simbolos_avisar_nao_usados(void);

int tabela_simbolos_quantidade(void);

#endif
