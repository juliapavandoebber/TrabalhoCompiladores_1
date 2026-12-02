#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "semantica.h"

#define MAX_MENSAGENS 200

static char erros[MAX_MENSAGENS][240];
static int  n_erros = 0;
static char avisos[MAX_MENSAGENS][240];
static int  n_avisos = 0;

void semantica_iniciar(void) {
    n_erros = 0;
    n_avisos = 0;
}

/* Formata "Erro/Aviso semantico [categoria] (L:linha): mensagem" */
static void registrar(char destino[][240], int *contador, const char *rotulo,
                      int linha, const char *categoria, const char *formato, va_list args) {
    char mensagem[160];

    if (*contador >= MAX_MENSAGENS) return;

    vsnprintf(mensagem, sizeof(mensagem), formato, args);
    snprintf(destino[*contador], 240, "%s semantico [%s] (L:%d): %s",
             rotulo, categoria, linha, mensagem);
    (*contador)++;
}

void semantica_erro(int linha, const char *categoria, const char *formato, ...) {
    va_list args;
    va_start(args, formato);
    registrar(erros, &n_erros, "Erro", linha, categoria, formato, args);
    va_end(args);
}

void semantica_aviso(int linha, const char *categoria, const char *formato, ...) {
    va_list args;
    va_start(args, formato);
    registrar(avisos, &n_avisos, "Aviso", linha, categoria, formato, args);
    va_end(args);
}

void semantica_imprimir_erros(FILE *saida) {
    int i;
    if (!saida) return;
    for (i = 0; i < n_erros; i++) fprintf(saida, "%s\n", erros[i]);
}

void semantica_imprimir_avisos(FILE *saida) {
    int i;
    if (!saida) return;
    for (i = 0; i < n_avisos; i++) fprintf(saida, "%s\n", avisos[i]);
}

int semantica_quantidade_erros(void)  { return n_erros;  }
int semantica_quantidade_avisos(void) { return n_avisos; }

/* ---------- classificacao dos tipos usada pelas regras de atributos ---------- */

/* Tipo ainda desconhecido: resultado de um erro anterior, nao deve gerar novo erro */
static int eh_indefinido(const char *tipo) {
    return tipo == NULL || tipo[0] == '\0' || strcmp(tipo, "indefinido") == 0;
}

static int eh_inteiro(const char *tipo) {
    return strcmp(tipo, "int") == 0 || strcmp(tipo, "long") == 0;
}

static int eh_real(const char *tipo) {
    return strcmp(tipo, "float") == 0 || strcmp(tipo, "double") == 0;
}

static int eh_numerico(const char *tipo) {
    return eh_inteiro(tipo) || eh_real(tipo);
}

int semantica_tipos_compativeis(const char *esperado, const char *obtido) {
    if (eh_indefinido(esperado) || eh_indefinido(obtido)) return 1;
    if (strcmp(esperado, obtido) == 0) return 1;
    /* coercao implicita permitida apenas dentro do grupo numerico */
    if (eh_numerico(esperado) && eh_numerico(obtido)) return 1;
    /* uma condicao logica tambem pode ser guardada em um numero */
    if (eh_numerico(esperado) && strcmp(obtido, "bool") == 0) return 1;
    if (strcmp(esperado, "bool") == 0 && eh_numerico(obtido)) return 1;
    return 0;
}

int semantica_tipo_eh_condicao(const char *tipo) {
    if (eh_indefinido(tipo)) return 1;
    return eh_numerico(tipo) || strcmp(tipo, "bool") == 0;
}

const char* semantica_tipo_operacao(const char *categoria, const char *tipo_esq,
                                    const char *operador, const char *tipo_dir, int linha) {
    static char resultado[20];

    /* operando com tipo desconhecido: avaliar a regra agora geraria erro falso */
    if (eh_indefinido(tipo_esq) || eh_indefinido(tipo_dir)) {
        strcpy(resultado, "indefinido");
        return resultado;
    }

    if (strcmp(categoria, "aritmetica") == 0) {
        if (eh_numerico(tipo_esq) && eh_numerico(tipo_dir)) {
            /* a coercao promove o resultado ao tipo mais abrangente */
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
        if (semantica_tipo_eh_condicao(tipo_esq) && semantica_tipo_eh_condicao(tipo_dir)) {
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
