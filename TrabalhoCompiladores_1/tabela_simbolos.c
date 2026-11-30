#include <string.h>
#include "tabela_simbolos.h"

static Simbolo tabela[MAX_SIMBOLOS];
static int n_simbolos = 0;

void tabela_simbolos_iniciar(void) {
    n_simbolos = 0;
}

/* Procura um identificador ja existente na tabela; retorna o indice ou -1 */
static int buscar_indice(const char *nome) {
    int i;
    for (i = 0; i < n_simbolos; i++) {
        if (strcmp(tabela[i].nome, nome) == 0) {
            return i;
        }
    }
    return -1;
}

Simbolo* tabela_simbolos_buscar(const char *nome) {
    int i = buscar_indice(nome);
    return (i == -1) ? NULL : &tabela[i];
}

/* Preenche os campos comuns a variaveis e funcoes e devolve o novo registro */
static Simbolo* inserir(const char *nome, const char *tipo, CategoriaSimbolo categoria, int linha) {
    Simbolo *s;

    if (n_simbolos >= MAX_SIMBOLOS) return NULL;

    s = &tabela[n_simbolos++];
    strncpy(s->nome, nome, sizeof(s->nome) - 1);
    s->nome[sizeof(s->nome) - 1] = '\0';
    strncpy(s->tipo, (tipo && tipo[0]) ? tipo : "indefinido", sizeof(s->tipo) - 1);
    s->tipo[sizeof(s->tipo) - 1] = '\0';
    s->categoria = categoria;
    s->linha_decl = linha;
    s->ocorrencias = 1;   /* a propria declaracao ja conta como uma ocorrencia */
    s->n_parametros = 0;
    return s;
}

int tabela_simbolos_declarar_variavel(const char *nome, const char *tipo, int linha) {
    if (buscar_indice(nome) != -1) return 0;
    return inserir(nome, tipo, CAT_VARIAVEL, linha) != NULL;
}

int tabela_simbolos_declarar_funcao(const char *nome, const char *tipo_retorno, int linha) {
    if (buscar_indice(nome) != -1) return 0;
    return inserir(nome, tipo_retorno, CAT_FUNCAO, linha) != NULL;
}

void tabela_simbolos_add_parametro(const char *nome_funcao, const char *tipo_param) {
    Simbolo *s = tabela_simbolos_buscar(nome_funcao);

    if (!s || s->categoria != CAT_FUNCAO) return;
    if (s->n_parametros >= MAX_PARAMETROS) return;

    strncpy(s->tipos_parametros[s->n_parametros], tipo_param, sizeof(s->tipos_parametros[0]) - 1);
    s->tipos_parametros[s->n_parametros][sizeof(s->tipos_parametros[0]) - 1] = '\0';
    s->n_parametros++;
}

void tabela_simbolos_registrar_uso(const char *nome) {
    Simbolo *s = tabela_simbolos_buscar(nome);
    if (s) s->ocorrencias++;
}

int tabela_simbolos_quantidade(void) {
    return n_simbolos;
}

void tabela_simbolos_imprimir(FILE *saida) {
    int i, j;
    if (!saida) return;

    fprintf(saida, "%-18s | %-10s | %-10s | %-8s | %-11s | %-22s\n",
            "Nome", "Categoria", "Tipo", "Linha", "Ocorrencias", "Parametros");
    fprintf(saida, "-------------------+------------+------------+----------+-------------+-----------------------\n");

    for (i = 0; i < n_simbolos; i++) {
        char params[120];

        strcpy(params, "-");
        if (tabela[i].categoria == CAT_FUNCAO) {
            if (tabela[i].n_parametros == 0) {
                strcpy(params, "(sem parametros)");
            } else {
                params[0] = '\0';
                for (j = 0; j < tabela[i].n_parametros; j++) {
                    if (j > 0) strcat(params, ", ");
                    strcat(params, tabela[i].tipos_parametros[j]);
                }
            }
        }

        fprintf(saida, "%-18s | %-10s | %-10s | %-8d | %-11d | %-22s\n",
                tabela[i].nome,
                tabela[i].categoria == CAT_FUNCAO ? "funcao" : "variavel",
                tabela[i].tipo,
                tabela[i].linha_decl,
                tabela[i].ocorrencias,
                params);
    }

    if (n_simbolos == 0) {
        fprintf(saida, "(nenhum identificador encontrado)\n");
    }
}
