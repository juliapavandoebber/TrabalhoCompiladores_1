#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "semantica.h"

#define MAX_ERROS_SEMANTICOS 200

static char erros[MAX_ERROS_SEMANTICOS][240];
static int n_erros = 0;

void semantica_iniciar(void) {
    n_erros = 0;
}

void semantica_erro(int linha, const char *categoria, const char *formato, ...) {
    char mensagem[160];
    va_list args;

    if (n_erros >= MAX_ERROS_SEMANTICOS) return;

    va_start(args, formato);
    vsnprintf(mensagem, sizeof(mensagem), formato, args);
    va_end(args);

    snprintf(erros[n_erros], sizeof(erros[n_erros]),
             "Erro semantico [%s] (L:%d): %s", categoria, linha, mensagem);
    n_erros++;
}

void semantica_imprimir_erros(FILE *saida) {
    int i;
    if (!saida) return;
    for (i = 0; i < n_erros; i++) {
        fprintf(saida, "%s\n", erros[i]);
    }
}

int semantica_quantidade_erros(void) {
    return n_erros;
}

/* ---------- classificacao dos tipos usada pelas regras de atributos ---------- */

/* Tipo ainda desconhecido: resultado de um erro anterior, nao deve gerar novo erro */
static int eh_indefinido(const char *tipo) {
    return tipo == NULL || tipo[0] == '\0' || strcmp(tipo, "indefinido") == 0;
}

static int eh_numerico(const char *tipo) {
    return strcmp(tipo, "int") == 0 || strcmp(tipo, "long") == 0 ||
           strcmp(tipo, "float") == 0 || strcmp(tipo, "double") == 0;
}

static int eh_inteiro(const char *tipo) {
    return strcmp(tipo, "int") == 0 || strcmp(tipo, "long") == 0;
}

static int eh_real(const char *tipo) {
    return strcmp(tipo, "float") == 0 || strcmp(tipo, "double") == 0;
}

int semantica_tipos_compativeis(const char *esperado, const char *obtido) {
    if (eh_indefinido(esperado) || eh_indefinido(obtido)) return 1;
    if (strcmp(esperado, obtido) == 0) return 1;
    /* coercao implicita permitida apenas dentro do grupo numerico */
    if (eh_numerico(esperado) && eh_numerico(obtido)) return 1;
    return 0;
}

const char* semantica_tipo_operacao(const char *categoria, const char *tipo_esq,
                                    const char *operador, const char *tipo_dir, int linha) {
    static char resultado[20];

    /* operando com tipo desconhecido: nao ha como avaliar a regra sem gerar erro falso */
    if (eh_indefinido(tipo_esq) || eh_indefinido(tipo_dir)) {
        strcpy(resultado, "indefinido");
        return resultado;
    }

    if (strcmp(categoria, "aritmetica") == 0) {
        if (eh_numerico(tipo_esq) && eh_numerico(tipo_dir)) {
            strcpy(resultado, (eh_real(tipo_esq) || eh_real(tipo_dir)) ? "float" : "int");
        } else {
            semantica_erro(linha, "Tipo incompativel em operacao aritmetica",
                           "operador '%s' nao se aplica aos tipos '%s' e '%s'",
                           operador, tipo_esq, tipo_dir);
            strcpy(resultado, "indefinido");
        }
    } else if (strcmp(categoria, "relacional") == 0) {
        if ((eh_numerico(tipo_esq) && eh_numerico(tipo_dir)) || strcmp(tipo_esq, tipo_dir) == 0) {
            strcpy(resultado, "bool");
        } else {
            semantica_erro(linha, "Tipo incompativel em comparacao",
                           "operador '%s' nao pode comparar os tipos '%s' e '%s'",
                           operador, tipo_esq, tipo_dir);
            strcpy(resultado, "bool");
        }
    } else if (strcmp(categoria, "logica") == 0) {
        int esq_ok = eh_numerico(tipo_esq) || strcmp(tipo_esq, "bool") == 0;
        int dir_ok = eh_numerico(tipo_dir) || strcmp(tipo_dir, "bool") == 0;
        if (esq_ok && dir_ok) {
            strcpy(resultado, "bool");
        } else {
            semantica_erro(linha, "Tipo incompativel em expressao logica",
                           "operador '%s' nao se aplica aos tipos '%s' e '%s'",
                           operador, tipo_esq, tipo_dir);
            strcpy(resultado, "bool");
        }
    } else {   /* bitwise */
        if (eh_inteiro(tipo_esq) && eh_inteiro(tipo_dir)) {
            strcpy(resultado, "int");
        } else {
            semantica_erro(linha, "Tipo incompativel em operacao bit a bit",
                           "operador '%s' exige operandos inteiros, recebeu '%s' e '%s'",
                           operador, tipo_esq, tipo_dir);
            strcpy(resultado, "int");
        }
    }

    return resultado;
}
