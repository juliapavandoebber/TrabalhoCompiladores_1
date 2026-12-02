#ifndef ARVORE_H
#define ARVORE_H

#include <stdio.h>

#define MAX_FILHOS 64

/*
 * No da arvore sintatica. Alem do rotulo, o no carrega os atributos calculados
 * pela gramatica de atributos:
 *   tipo         -> atributo sintetizado com o tipo da construcao;
 *   eh_constante -> 1 quando a subarvore e uma expressao constante;
 *   valor        -> valor da expressao constante (usado, p.ex., para detectar
 *                   divisao por zero em tempo de compilacao).
 */
typedef struct NoAST {
    char   rotulo[160];
    char   tipo[20];
    int    linha;
    int    eh_constante;
    double valor;
    struct NoAST *filhos[MAX_FILHOS];
    int    n_filhos;
} NoAST;

/* Cria um no (regra gramatical ou folha com o lexema do terminal) */
NoAST* no_criar(const char *rotulo, int linha);

/* Cria um no de regra ja anexando "n_filhos" filhos passados como argumentos */
NoAST* no_regra(const char *rotulo, int linha, int n_filhos, ...);

/* Define o atributo sintetizado "tipo" do no */
void no_set_tipo(NoAST *no, const char *tipo);

/* Define os atributos "eh_constante" e "valor" do no */
void no_set_constante(NoAST *no, double valor);

/* Copia os atributos semanticos (tipo, eh_constante, valor) de "origem" para "destino" */
void no_copiar_atributos(NoAST *destino, const NoAST *origem);

/* Anexa "filho" a "pai". Filhos NULL sao ignorados (recuperacao de erro sintatico) */
void no_add_filho(NoAST *pai, NoAST *filho);

/* Imprime a arvore em formato de diretorio (estilo "tree") */
void arvore_imprimir(NoAST *raiz, FILE *saida);

/* Libera toda a memoria alocada para a arvore */
void arvore_liberar(NoAST *raiz);

#endif
