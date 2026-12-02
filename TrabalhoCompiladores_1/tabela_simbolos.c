#include <string.h>
#include "tabela_simbolos.h"
#include "semantica.h"

static Simbolo tabela[MAX_SIMBOLOS];
static int  n_simbolos = 0;
static char escopo_atual[MAX_NOME] = "global";

void tabela_simbolos_iniciar(void) {
    n_simbolos = 0;
    strcpy(escopo_atual, "global");
}

const char* tabela_simbolos_escopo_atual(void) {
    return escopo_atual;
}

void tabela_simbolos_abrir_escopo(const char *nome_funcao) {
    strncpy(escopo_atual, (nome_funcao && nome_funcao[0]) ? nome_funcao : "global",
            sizeof(escopo_atual) - 1);
    escopo_atual[sizeof(escopo_atual) - 1] = '\0';
}

/* Fecha o escopo corrente: os simbolos locais saem de vista, mas continuam na
 * tabela para que ela possa ser impressa por completo no final da analise. */
void tabela_simbolos_fechar_escopo(void) {
    int i;
    for (i = 0; i < n_simbolos; i++) {
        if (strcmp(tabela[i].escopo, escopo_atual) == 0) {
            tabela[i].ativo = 0;
        }
    }
    strcpy(escopo_atual, "global");
}

/* A busca percorre a tabela de tras para frente: assim um simbolo local sempre
 * e encontrado antes de um global de mesmo nome (regra de sombreamento). */
Simbolo* tabela_simbolos_buscar(const char *nome) {
    int i;
    for (i = n_simbolos - 1; i >= 0; i--) {
        if (tabela[i].ativo && strcmp(tabela[i].nome, nome) == 0) {
            return &tabela[i];
        }
    }
    return NULL;
}

Simbolo* tabela_simbolos_buscar_escopo_atual(const char *nome) {
    int i;
    for (i = n_simbolos - 1; i >= 0; i--) {
        if (tabela[i].ativo && strcmp(tabela[i].nome, nome) == 0 &&
            strcmp(tabela[i].escopo, escopo_atual) == 0) {
            return &tabela[i];
        }
    }
    return NULL;
}

Simbolo* tabela_simbolos_declarar(const char *nome, const char *tipo,
                                  CategoriaSimbolo categoria, int linha) {
    Simbolo *s;

    if (n_simbolos >= MAX_SIMBOLOS) return NULL;
    if (tabela_simbolos_buscar_escopo_atual(nome) != NULL) return NULL;

    s = &tabela[n_simbolos++];
    strncpy(s->nome, nome, sizeof(s->nome) - 1);
    s->nome[sizeof(s->nome) - 1] = '\0';
    strncpy(s->tipo, (tipo && tipo[0]) ? tipo : "indefinido", sizeof(s->tipo) - 1);
    s->tipo[sizeof(s->tipo) - 1] = '\0';
    strncpy(s->escopo, escopo_atual, sizeof(s->escopo) - 1);
    s->escopo[sizeof(s->escopo) - 1] = '\0';
    s->categoria = categoria;
    s->linha_decl = linha;
    s->ocorrencias = 0;
    /* parametros e funcoes ja chegam "prontos para uso" */
    s->inicializada = (categoria != CAT_VARIAVEL);
    s->avisado = 0;
    s->ativo = 1;
    s->n_parametros = 0;
    return s;
}

void tabela_simbolos_add_parametro(const char *nome_funcao, const char *tipo_param) {
    Simbolo *s = tabela_simbolos_buscar(nome_funcao);

    if (!s || s->categoria != CAT_FUNCAO) return;
    if (s->n_parametros >= MAX_PARAMETROS) return;

    strncpy(s->tipos_parametros[s->n_parametros], tipo_param,
            sizeof(s->tipos_parametros[0]) - 1);
    s->tipos_parametros[s->n_parametros][sizeof(s->tipos_parametros[0]) - 1] = '\0';
    s->n_parametros++;
}

void tabela_simbolos_registrar_uso(const char *nome) {
    Simbolo *s = tabela_simbolos_buscar(nome);
    if (s) s->ocorrencias++;
}

void tabela_simbolos_marcar_inicializada(const char *nome) {
    Simbolo *s = tabela_simbolos_buscar(nome);
    if (s) s->inicializada = 1;
}

int tabela_simbolos_quantidade(void) {
    return n_simbolos;
}

int tabela_simbolos_avisar_nao_usados(void) {
    int i, total = 0;

    for (i = 0; i < n_simbolos; i++) {
        if (tabela[i].ocorrencias > 0) continue;
        if (tabela[i].categoria == CAT_FUNCAO && strcmp(tabela[i].nome, "main") == 0) continue;

        semantica_aviso(tabela[i].linha_decl, "Identificador declarado e nao utilizado",
                        "'%s' foi declarado no escopo '%s' e nunca e usado",
                        tabela[i].nome, tabela[i].escopo);
        total++;
    }
    return total;
}

static const char* nome_categoria(CategoriaSimbolo c) {
    if (c == CAT_FUNCAO)    return "funcao";
    if (c == CAT_PARAMETRO) return "parametro";
    return "variavel";
}

/* Monta a coluna "Parametros": assinatura das funcoes, "-" para as variaveis */
static void montar_parametros(const Simbolo *s, char *destino, size_t tamanho) {
    int j;

    if (s->categoria != CAT_FUNCAO) {
        snprintf(destino, tamanho, "-");
        return;
    }
    if (s->n_parametros == 0) {
        snprintf(destino, tamanho, "(vazio)");
        return;
    }

    destino[0] = '\0';
    for (j = 0; j < s->n_parametros; j++) {
        if (j > 0) strncat(destino, ", ", tamanho - strlen(destino) - 1);
        strncat(destino, s->tipos_parametros[j], tamanho - strlen(destino) - 1);
    }
}

void tabela_simbolos_imprimir(FILE *saida) {
    int i;
    if (!saida) return;

    fprintf(saida, "%-16s | %-10s | %-10s | %-10s | %-5s | %-5s | %-11s | %-20s\n",
            "Nome", "Categoria", "Tipo", "Escopo", "Linha", "Inic.", "Ocorrencias", "Parametros");
    fprintf(saida, "-----------------+------------+------------+------------+-------+-------+"
                   "-------------+---------------------\n");

    for (i = 0; i < n_simbolos; i++) {
        char params[128];
        montar_parametros(&tabela[i], params, sizeof(params));

        fprintf(saida, "%-16s | %-10s | %-10s | %-10s | %-5d | %-5s | %-11d | %-20s\n",
                tabela[i].nome,
                nome_categoria(tabela[i].categoria),
                tabela[i].tipo,
                tabela[i].escopo,
                tabela[i].linha_decl,
                /* "inicializada" so faz sentido para variaveis */
                tabela[i].categoria == CAT_FUNCAO ? "-" :
                    (tabela[i].inicializada ? "sim" : "nao"),
                tabela[i].ocorrencias,
                params);
    }

    if (n_simbolos == 0) {
        fprintf(saida, "(nenhum identificador encontrado)\n");
    }
}
