#ifndef SEMANTICA_H
#define SEMANTICA_H

#include <stdio.h>

/* Reinicia a lista de erros semanticos (chamada antes de processar um novo fonte) */
void semantica_iniciar(void);

/*
 * Registra um erro semantico.
 * "categoria" e o tipo do erro mostrado na tela (ex.: "Variavel nao declarada")
 * e "linha" e a linha do fonte em que o problema foi detectado.
 */
void semantica_erro(int linha, const char *categoria, const char *formato, ...);

/* Imprime, um por linha, todos os erros semanticos encontrados */
void semantica_imprimir_erros(FILE *saida);

/* Quantidade de erros semanticos encontrados */
int semantica_quantidade_erros(void);

/*
 * Regra de compatibilidade de tipos da gramatica de atributos.
 * Retorna 1 quando um valor do tipo "obtido" pode ser atribuido a um destino do
 * tipo "esperado" (tipos iguais ou coercao implicita entre tipos numericos).
 * Tipos "indefinido"/vazio sao sempre aceitos para nao propagar erros em cascata.
 */
int semantica_tipos_compativeis(const char *esperado, const char *obtido);

/*
 * Calcula o atributo sintetizado "tipo" de uma operacao binaria e, quando os
 * operandos sao incompativeis, registra o erro semantico correspondente.
 * "categoria" seleciona a regra aplicada: "aritmetica", "relacional",
 * "logica" ou "bitwise".
 */
const char* semantica_tipo_operacao(const char *categoria, const char *tipo_esq,
                                    const char *operador, const char *tipo_dir, int linha);

#endif
