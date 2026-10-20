#ifndef TABELA_SIMBOLOS_H
#define TABELA_SIMBOLOS_H

#include <stdio.h>

#define MAX_SIMBOLOS 1000

typedef struct {
    char nome[100];
    char tipo[20];      /* tipo declarado (int, float, ...) ou "indefinido" */
    int linha_decl;      /* linha da primeira ocorrencia (declaracao) */
    int ocorrencias;      /* quantas vezes o identificador aparece no fonte */
} Simbolo;

/* Reinicia a tabela de simbolos (deve ser chamada antes de processar um novo fonte) */
void tabela_simbolos_iniciar(void);

/*
 * Insere um identificador novo ou atualiza um existente.
 * Se "tipo" for NULL, apenas registra mais uma ocorrencia (uso da variavel).
 * Se "tipo" for informado, define/atualiza o tipo associado ao identificador
 * (usado quando o identificador aparece logo apos uma palavra reservada de tipo).
 */
void tabela_simbolos_inserir(const char *nome, const char *tipo, int linha);

/* Imprime a Tabela 2 (Tabela de Simbolos) no arquivo de saida informado */
void tabela_simbolos_imprimir(FILE *saida);

/* Quantidade de simbolos (identificadores distintos) atualmente na tabela */
int tabela_simbolos_quantidade(void);

#endif
