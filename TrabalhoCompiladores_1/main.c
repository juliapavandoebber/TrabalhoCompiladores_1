/* ==========================================================================
 * main.c - Programa principal do compilador da linguagem Pakao
 *
 * Fluxo: le o nome do fonte -> analise lexica (Tabelas 1 e 3) -> analise
 * sintatica com yacc, que dispara as acoes semanticas (Tabela 2) -> gravacao
 * do relatorio de saida e da arvore sintatica.
 * ========================================================================== */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lexico.h"
#include "sintatico.h"
#include "arvore.h"
#include "tabela_simbolos.h"
#include "semantica.h"

/* Le o nome do arquivo digitado pelo usuario, sem a quebra de linha */
static void ler_nome_arquivo(char *destino, size_t tamanho) {
    size_t n;

    printf("-----------------------------------------\n");
    printf("Digite o nome do arquivo fonte para ler:\n> ");
    if (!fgets(destino, (int) tamanho, stdin)) {
        destino[0] = '\0';
        return;
    }

    n = strlen(destino);
    while (n > 0 && (destino[n - 1] == '\n' || destino[n - 1] == '\r' ||
                     destino[n - 1] == ' '  || destino[n - 1] == '\t')) {
        destino[--n] = '\0';
    }
}

/* Grava o relatorio completo da compilacao no arquivo de saida */
static void gravar_relatorio(FILE *saida, int erros_lexicos, int erros_sintaticos,
                             int erros_semanticos, int avisos) {
    fprintf(saida, "=========== TABELA 1: TOKENS RECONHECIDOS ===========\n");
    lexico_imprimir_tabela_tokens(saida);

    fprintf(saida, "\n=========== TABELA 3: ERROS LEXICOS ===========\n");
    lexico_imprimir_tabela_erros(saida);

    fprintf(saida, "\n=========== TABELA 2: TABELA DE SIMBOLOS ===========\n");
    tabela_simbolos_imprimir(saida);

    fprintf(saida, "\n=========== ANALISE SINTATICA ===========\n");
    if (erros_sintaticos == 0) {
        fprintf(saida, "Nenhum erro sintatico encontrado.\n");
    } else {
        fprintf(saida, "Foram encontrados %d erro(s) sintatico(s):\n", erros_sintaticos);
        sintatico_imprimir_erros(saida);
    }

    fprintf(saida, "\n=========== ANALISE SEMANTICA ===========\n");
    if (erros_semanticos == 0) {
        fprintf(saida, "Nenhum erro semantico encontrado.\n");
    } else {
        fprintf(saida, "Foram encontrados %d erro(s) semantico(s):\n", erros_semanticos);
        semantica_imprimir_erros(saida);
    }
    if (avisos > 0) {
        fprintf(saida, "\n%d aviso(s) semantico(s):\n", avisos);
        semantica_imprimir_avisos(saida);
    }

    fprintf(saida, "\n=========== RESUMO ===========\n");
    fprintf(saida, "Erros lexicos....: %d\n", erros_lexicos);
    fprintf(saida, "Erros sintaticos.: %d\n", erros_sintaticos);
    fprintf(saida, "Erros semanticos.: %d\n", erros_semanticos);
    fprintf(saida, "Avisos...........: %d\n", avisos);
}

/* Mostra na tela o tipo e a linha de cada erro encontrado */
static void exibir_resumo(int erros_lexicos, int erros_sintaticos,
                          int erros_semanticos, int avisos) {
    printf("\n--------- RESUMO DA ANALISE ---------\n");

    printf("Erros lexicos....: %d\n", erros_lexicos);
    lexico_listar_erros(stdout);

    printf("Erros sintaticos.: %d\n", erros_sintaticos);
    sintatico_imprimir_erros(stdout);

    printf("Erros semanticos.: %d\n", erros_semanticos);
    semantica_imprimir_erros(stdout);

    if (avisos > 0) {
        printf("Avisos...........: %d\n", avisos);
        semantica_imprimir_avisos(stdout);
    }
    printf("-------------------------------------\n");
}

int main(void) {
    char nome_arquivo[120];
    char nome_saida[160];
    char nome_arvore[160];
    FILE *fonte;
    FILE *saida;
    NoAST *raiz;
    int erros_lexicos, erros_sintaticos, erros_semanticos, avisos;

    ler_nome_arquivo(nome_arquivo, sizeof(nome_arquivo));

    fonte = fopen(nome_arquivo, "r");
    if (!fonte) {
        printf("ERRO: O arquivo '%s' nao foi encontrado.\n", nome_arquivo);
        return 1;
    }

    sprintf(nome_saida, "saida_%s", nome_arquivo);
    saida = fopen(nome_saida, "w");
    if (!saida) {
        printf("ERRO: nao foi possivel criar o arquivo '%s'.\n", nome_saida);
        fclose(fonte);
        return 1;
    }

    tabela_simbolos_iniciar();
    semantica_iniciar();

    /* 1a passagem: monta a Tabela 1 (tokens) e a Tabela 3 (erros lexicos) */
    printf("\nProcessando analise lexica...\n");
    lexico_varrer_arquivo(fonte);
    erros_lexicos = lexico_quantidade_erros();

    /* 2a passagem: o yacc consome os tokens e executa as acoes semanticas */
    printf("Processando analise sintatica e semantica...\n");
    lexico_preparar_parsing(fonte);
    raiz = sintatico_executar();

    erros_sintaticos = sintatico_quantidade_erros();
    avisos = tabela_simbolos_avisar_nao_usados();
    erros_semanticos = semantica_quantidade_erros();

    gravar_relatorio(saida, erros_lexicos, erros_sintaticos, erros_semanticos, avisos);

    /* a arvore sintatica so e gerada quando o fonte esta integralmente correto */
    if (erros_lexicos == 0 && erros_sintaticos == 0 && erros_semanticos == 0 && raiz) {
        FILE *arquivo_arvore;

        sprintf(nome_arvore, "arvores_%s", nome_arquivo);
        arquivo_arvore = fopen(nome_arvore, "w");
        if (arquivo_arvore) {
            arvore_imprimir(raiz, arquivo_arvore);
            fclose(arquivo_arvore);
            fprintf(saida, "\nArvore sintatica gravada em: %s\n", nome_arvore);
            printf("Arvore sintatica gravada em: %s\n", nome_arvore);
        }
    } else {
        fprintf(saida, "\nArvore sintatica nao gerada (o codigo-fonte contem erros).\n");
    }

    arvore_liberar(raiz);
    fclose(saida);
    fclose(fonte);

    exibir_resumo(erros_lexicos, erros_sintaticos, erros_semanticos, avisos);

    printf("CONCLUIDO!\n");
    printf("Verifique o arquivo: %s\n", nome_saida);
    printf("-----------------------------------------\n");
    return 0;
}
