# Relatório Técnico — Trabalho 3

## Compilador da linguagem *Pakao* — Análise Léxica, Sintática e Semântica

**UNIOESTE — Universidade Estadual do Oeste do Paraná**
Curso de Ciência da Computação — 3º ano
Disciplina de Compiladores — Profª Fabiana

---

## 1. Visão geral do software

O software simula as três primeiras fases de um compilador para a linguagem fictícia
**Pakao**, construídas de forma incremental ao longo dos três trabalhos da disciplina:

| Trabalho | Fase entregue | Produto principal |
|---|---|---|
| 1 | Análise léxica | Scanner em Lex/Flex com 15 classes de token e detecção de erros léxicos |
| 2 | Análise sintática | Reconhecimento da gramática da linguagem, árvore e recuperação de erros |
| 3 | Análise semântica | Gramática de atributos, tabela de símbolos com atributos e verificação de tipos |

Ao ser executado, o programa pede o nome do arquivo-fonte, processa as três fases e
grava um relatório completo em `saida_<fonte>.txt`, além de exibir na tela um resumo
com **o tipo de cada erro e a linha em que ele ocorreu**. Quando o código-fonte não
possui nenhum erro (léxico, sintático ou semântico), a árvore sintática anotada com os
atributos semânticos é gravada em `arvores_<fonte>.txt`.

> **Mudança central do Trabalho 3:** o analisador sintático, que no Trabalho 2 era um
> parser descendente recursivo escrito à mão, foi **reimplementado com o yacc (bison)**.
> A gramática passou a ser declarativa e a análise semântica passou a ser expressa
> diretamente como **ações semânticas anexadas às produções**, que é a forma canônica
> de escrever uma gramática de atributos (Aho et al., 2008, cap. 5). A seção 3.6
> detalha todas as consequências dessa troca.

### 1.1 Arquitetura e fluxo de execução

```
                       arquivo-fonte
                             │
          ┌──────────────────┴───────────────────┐
          │ 1ª PASSAGEM: varredura léxica        │   lexico_varrer_arquivo()
          │ yylex() em laço, sem o parser        │   (trab_1.l)
          └──────────────────┬───────────────────┘
                             ├──► TokenNode*   ──────► Tabela 1 (tokens válidos)
                             └──► ErroLexNode* ──────► Tabela 3 (erros léxicos)
                             │
                 rewind() + yyrestart()
                             │
          ┌──────────────────┴───────────────────┐
          │ 2ª PASSAGEM: yyparse()               │   sintatico_executar()
          │  • gramática LALR(1)  (trab_1.y)     │   (trab_1.y)
          │  • ações semânticas nas produções    │   (semantica.c, tabela_simbolos.c)
          │  • yylex() devolve um token por vez  │
          └──────────────────┬───────────────────┘
                             ├──► NoAST*  ───────────► árvore anotada com os atributos
                             ├──► Tabela de Símbolos ─► Tabela 2
                             ├──► erros sintáticos ──► seção ANÁLISE SINTÁTICA
                             └──► erros semânticos ──► seção ANÁLISE SEMÂNTICA
                             │
                             ▼
     saida_<fonte>.txt   +   arvores_<fonte>.txt (apenas se não houver erros)
```

**Por que duas passagens?** Com o yacc quem comanda a leitura é o `yyparse()`: ele pede
um token de cada vez ao `yylex()`. Se usássemos uma passagem só, a Tabela 1 e a Tabela 3
ficariam incompletas sempre que o parser interrompesse a análise antes do fim do
arquivo. A primeira passagem percorre o fonte inteiro apenas para montar as duas
tabelas léxicas; a segunda rebobina o arquivo (`rewind` + `yyrestart`) e alimenta o
parser. A variável `fase_tabelas` controla em qual das duas o scanner está:

```c
/* trab_1.l */
static int entregar(ClasseToken classe, int codigo) {
    strncpy(yylval.tok.lexema, yytext, MAX_LEXEMA - 1);
    yylval.tok.lexema[MAX_LEXEMA - 1] = '\0';
    yylval.tok.linha  = linha;
    yylval.tok.coluna = coluna;
    linha_token = linha;

    if (fase_tabelas) adicionar_token(yytext, classe);
    coluna += yyleng;
    return codigo;
}
```

As análises **sintática e semântica**, essas sim, acontecem em uma única passagem: cada
vez que o yacc reduz uma produção, a ação semântica correspondente é executada. Esse é
o modelo de tradução dirigida pela sintaxe para gramáticas S-atribuídas e L-atribuídas,
que podem ser avaliadas em uma só varredura da esquerda para a direita.

### 1.2 Arquivos do projeto

| Arquivo | Conteúdo |
|---|---|
| `trab_1.l` | Especificação **Lex/Flex**: expressões regulares, tabelas léxicas e entrega dos tokens ao parser |
| `trab_1.y` | Especificação **Yacc/Bison**: gramática da linguagem **e** gramática de atributos (ações semânticas) |
| `main.c` | Programa principal: lê o nome do fonte, orquestra as fases e grava os relatórios |
| `token.h` | Enumeração das 15 classes de token, `InfoToken` (atributos léxicos) e as listas das tabelas |
| `lexico.h` | Interface pública do analisador léxico |
| `sintatico.h` | Interface pública do analisador sintático |
| `semantica.h` / `semantica.c` | Regras de tipos da gramática de atributos e registro de erros/avisos |
| `tabela_simbolos.h` / `.c` | Tabela de símbolos com escopos e os atributos de cada identificador |
| `arvore.h` / `arvore.c` | Árvore sintática anotada com os atributos `tipo`, `eh_constante` e `valor` |
| `compilar.bat` | Script de compilação (bison → flex → gcc) |
| `fonte1.txt` | Programa-exemplo **correto** (sem nenhum erro) |
| `fonte2.txt` | Programa-exemplo **incorreto** (erros léxicos, sintáticos e semânticos) |
| `trab_1.output` | Relatório do bison: gramática numerada, autômato LALR e **0 conflitos** |
| `RELATORIO_TRABALHO3.md` | Este relatório |
| `DOCUMENTACAO_TRABALHO2.md` | Relatório do Trabalho 2, mantido como registro histórico |

Arquivos gerados automaticamente: `trab_1.tab.c`, `trab_1.tab.h` (bison), `lex.yy.c`
(flex), `a.exe` (gcc), `saida_*.txt` e `arvores_*.txt` (execução).

**Alterações na organização do projeto no Trabalho 3:**

| Arquivo | O que aconteceu |
|---|---|
| `parser.c` / `parser.h` | **removidos** — o parser descendente recursivo deu lugar a `trab_1.y` |
| `main.c` | **criado** — o `main()` saiu de dentro de `trab_1.l`, que ficou só com o léxico |
| `lexico.h` / `sintatico.h` | **criados** — interfaces públicas das duas fases, antes implícitas |
| `trab_1.y`, `compilar.bat` | **criados** |
| `teste.txt`, `teste2.txt`, `saida_teste.txt`, `saida_teste2.txt`, `arvores_teste2.txt` | **removidos** — fontes de teste e saídas dos Trabalhos 1 e 2, substituídos por `fonte1.txt` e `fonte2.txt`, que são os exigidos pela especificação |

### 1.3 Como compilar e executar

```sh
bison -d -v trab_1.y     # gera trab_1.tab.c e trab_1.tab.h
flex trab_1.l            # gera lex.yy.c
gcc -o a.exe main.c trab_1.tab.c lex.yy.c arvore.c tabela_simbolos.c semantica.c
a.exe
```

No Windows basta executar **`compilar.bat`**, que faz os três passos acima. O script
também contorna uma limitação do bison instalado em `C:\Flex Windows`: ao chamar o
pré-processador `m4`, o bison passa o caminho dos seus arquivos de apoio **sem aspas**,
e o espaço em "Flex Windows" quebra a chamada. O script converte o caminho para o
formato curto 8.3 antes de invocá-lo:

```bat
for %%I in ("C:\Flex Windows\bison\share\bison") do set "BISON_PKGDATADIR=%%~sI"
```

O programa pergunta o nome do arquivo-fonte (`fonte1.txt` ou `fonte2.txt`).

---

## 2. Etapa Léxica

### 2.1 Classes de token

O analisador léxico reconhece **15 classes de token** (`token.h`), produzidas pelas
expressões regulares da seção de definições de `trab_1.l`. A classe é usada na
impressão da Tabela 1; ao parser o scanner entrega o **código de token declarado no
yacc**.

| # | Classe (Tabela 1) | Expressão regular / lexemas | Token entregue ao yacc |
|---|---|---|---|
| 1 | `TK_RESERVADA` | `while`, `for`, `if`, `else`, `do`, `int`, `void`, `float`, `double`, `long`, `than`, `bool`, `char`, `string`, `return`, `break`, `struct`, `type`, `static`, `const`, `def`, `import`, `try`, `catch`, `throw`, `read`, `write` | `TK_IF`, `TK_INT`, … (um por palavra) |
| 2 | `TK_IDENTIFICADOR` | `{LETRA}({LETRA}\|{DIGITO}\|"_")*` | `TK_ID` |
| 3 | `TK_INTEIRO` | `{DIGITO}+` | `TK_LIT_INT` |
| 4 | `TK_FLOAT` | `{DIGITO}+"."{DIGITO}+` | `TK_LIT_FLOAT` |
| 5 | `TK_STRING` | `\"[^\n\"]*\"` | `TK_LIT_STRING` |
| 6 | `TK_CHAR` | `\'({LETRA}\|{DIGITO})\'` | `TK_LIT_CHAR` |
| 7 | `TK_OP_ARITMETICO` | `+` `-` `*` `/` `++` `--` | `'+'` `'-'` `'*'` `'/'` `TK_INCR` `TK_DECR` |
| 8 | `TK_OP_RELACIONAL` | `==` `!=` `>` `<` `>=` `<=` | `TK_IGUAL` `TK_DIFERENTE` `'>'` `'<'` `TK_MAIOR_IGUAL` `TK_MENOR_IGUAL` |
| 9 | `TK_OP_LOGICO` | `&&` `\|\|` `!` | `TK_E` `TK_OU` `'!'` |
| 10 | `TK_OP_ATRIBUICAO` | `=` `+=` `-=` `*=` `/=` | `'='` `TK_ATRIB_SOMA` … |
| 11 | `TK_OP_BITWISE` | `&` `\|` `^` `~` `<<` `>>` | `'&'` `'\|'` `'^'` `'~'` `TK_SHL` `TK_SHR` |
| 12 | `TK_PARENTESES` | `(` `)` | `'('` `')'` |
| 13 | `TK_CHAVES` | `{` `}` | `'{'` `'}'` |
| 14 | `TK_COLCHETES` | `[` `]` | `'['` `']'` |
| 15 | `TK_PONTUACAO` | `,` `.` `;` `:` | `','` `'.'` `';'` `':'` |

Comentários de linha (`// ...`) e de bloco (`/* ... */`, implementado com o estado
exclusivo `%x COMENTARIO_BLOCO`) são descartados pelo scanner, contando corretamente as
quebras de linha internas, e por isso não chegam ao analisador sintático.

A tradução de palavra reservada para token é feita por uma única função, o que mantém a
seção de regras enxuta:

```c
/* trab_1.l — traduz a palavra reservada para o token correspondente da gramatica */
static int codigo_reservada(const char *lexema) {
    if (strcmp(lexema, "int")    == 0) return TK_INT;
    if (strcmp(lexema, "float")  == 0) return TK_FLOAT;
    /* ... */
    if (strcmp(lexema, "def")    == 0) return TK_DEF;
    /* reservadas previstas na linguagem mas ainda sem construcao propria */
    return TK_RESERVADA_LIVRE;
}
```

### 2.2 Erros léxicos tratados

| Erro | Padrão que o detecta |
|---|---|
| Caractere inválido | `.` (regra final, captura qualquer símbolo fora do alfabeto) |
| String não fechada | `\"[^\"\n]*\n` |
| Identificador malformado (começa com dígito) | `{DIGITO}+({LETRA}\|"_")({LETRA}\|{DIGITO}\|"_")*` |
| Float sem casas decimais | `{DIGITO}+"."` |
| Comentário de bloco não fechado | `<COMENTARIO_BLOCO><<EOF>>` |

Cada erro é registrado por `registrar_erro_lexico()` em uma lista encadeada própria
(`ErroLexNode`), **separada** da lista de tokens válidos, e impressa na Tabela 3 com
lexema, motivo, linha e coluna. As regras de erro **não executam `return`**: o scanner
simplesmente continua a varredura, de modo que um erro léxico não interrompe a análise
nem impede que os tokens seguintes cheguem ao parser.

### 2.3 Alterações feitas na etapa léxica

**No Trabalho 2:**

- Criação da 15ª classe `TK_OP_BITWISE` (`&`, `|`, `^`, `~`, `<<`, `>>`).
- Novas palavras reservadas `read` e `write` para os comandos de entrada e saída.
- Suporte a comentários de bloco `/* ... */`.
- Separação dos erros léxicos em uma lista/tabela própria.

**No Trabalho 3:**

1. **O scanner passou a devolver tokens ao parser.** Antes ele guardava todos os tokens
   em um vetor (`vetor_tokens[]`) que o parser escrito à mão consumia depois. Com o
   yacc, cada regra termina em `return entregar(...)`, e o vetor foi eliminado.

2. **Os atributos léxicos passam pelo `yylval`.** O lexema, a linha e a coluna de cada
   token são copiados para `yylval.tok` (tipo `InfoToken`), que é exatamente o canal
   pelo qual as ações semânticas do yacc recebem os atributos do terminal.

3. **O sinal foi removido dos literais numéricos.** O padrão antigo era
   `INTEIRO ("+"|"-")?{DIGITO}+`, o que fazia a expressão `2+3` ser lida como os tokens
   `2` e `+3` — dois literais seguidos, um erro sintático. Agora `INTEIRO {DIGITO}+` e o
   sinal é tratado como **operador unário na gramática** (`'-' expressao %prec UNARIO`),
   que é o lugar correto para ele.

4. **Limpeza da classe de operadores aritméticos.** A classe listava `\`, `:`, `x` e `.`
   como operadores aritméticos. O `x` em especial é nocivo: confunde-se com um
   identificador de uma letra. A classe passou a conter apenas `+ - * / ++ --`, e `.` e
   `:` ficaram só na classe de pontuação.

5. **Varredura em duas passagens**, pelo motivo explicado na seção 1.1.

6. **A tabela de símbolos deixou de ser preenchida pelo scanner** (alteração já iniciada
   no Trabalho 3 e mantida): só o analisador sintático sabe se um identificador está em
   posição de declaração ou de uso, distinção indispensável para detectar variável não
   declarada e redeclaração. Quem insere e consulta a tabela são as ações semânticas de
   `trab_1.y`.

---

## 3. Etapa Sintática

### 3.1 Por que yacc

O Trabalho 2 usava um parser **descendente recursivo (LL(1))** escrito à mão. O
Trabalho 3 o substitui por um parser **ascendente LALR(1) gerado pelo yacc (bison)** a
partir do arquivo `trab_1.y`. As vantagens práticas obtidas:

| Aspecto | Parser à mão (Trab. 2) | Yacc (Trab. 3) |
|---|---|---|
| Gramática | implícita no código C das funções `r_*` | **declarada explicitamente** em `trab_1.y` |
| Precedência de operadores | cascata de 6 não-terminais (`expressao_logica` → … → `fator`) | 11 linhas `%left`/`%right` |
| Recursão à esquerda | proibida (travaria o parser) | **permitida** — é a forma natural no LALR |
| Ambiguidade | precisa ser evitada manualmente | detectada e **relatada** pelo gerador (`trab_1.output`) |
| Ações semânticas | chamadas espalhadas no corpo das funções | **anexadas à produção**, como na notação formal da gramática de atributos |

O bison confirma que a gramática está bem formada: **0 conflitos shift/reduce e 0
reduce/reduce**, 106 produções e 187 estados no autômato LALR (ver `trab_1.output`).

### 3.2 A gramática (EBNF)

Notação: `[ ]` = opcional, `{ }` = zero ou mais repetições, `|` = alternativa.

| # | Regra | EBNF | Não-terminal em `trab_1.y` |
|---|-------|------|--------|
| 1 | `programa` | `{ declaracao_biblioteca } { declaracao_funcao }` | `programa` |
| 2 | `declaracao_biblioteca` | `"import" (identificador \| string) ";"` | `declaracao_biblioteca` |
| 3 | `declaracao_funcao` | `cabecalho_funcao [lista_parametros] ")" bloco` | `declaracao_funcao` |
| 4 | `cabecalho_funcao` | `["def"] tipo identificador "("` | `cabecalho_funcao` |
| 5 | `lista_parametros` | `parametro { "," parametro }` | `lista_parametros` |
| 6 | `parametro` | `tipo identificador` | `parametro` |
| 7 | `tipo` | `"int" \| "float" \| "double" \| "long" \| "bool" \| "char" \| "string" \| "void"` | `tipo` |
| 8 | `bloco` | `"{" { comando } "}"` | `bloco`, `lista_comandos` |
| 9 | `comando` | `declaracao_variavel \| atribuicao \| incremento ";" \| condicional \| repeticao \| comando_leitura \| comando_escrita \| comando_retorno \| chamada_comando \| bloco \| "break" ";" \| ";"` | `comando` |
| 10 | `declaracao_variavel` | `tipo identificador ["=" expressao] ";"` | `declaracao_variavel` |
| 11 | `atribuicao` | `atribuicao_simples ";"` | `atribuicao` |
| 12 | `atribuicao_simples` | `identificador operador_atribuicao expressao` | `atribuicao_simples` |
| 13 | `operador_atribuicao` | `"=" \| "+=" \| "-=" \| "*=" \| "/="` | `operador_atribuicao` |
| 14 | `incremento` | `identificador ("++" \| "--")` | `incremento` |
| 15 | `condicional` | `"if" "(" expressao ")" bloco ["else" (bloco \| condicional)]` | `condicional` |
| 16 | `repeticao` | `laco_while \| laco_for \| laco_do_while` | `repeticao` |
| 17 | `laco_while` | `"while" "(" expressao ")" bloco` | `laco_while` |
| 18 | `laco_for` | `"for" "(" inicializacao_for expressao ";" passo_for ")" bloco` | `laco_for` |
| 19 | `inicializacao_for` | `declaracao_variavel \| atribuicao` | `inicializacao_for` |
| 20 | `passo_for` | `incremento \| atribuicao_simples` | `passo_for` |
| 21 | `laco_do_while` | `"do" bloco "while" "(" expressao ")" ";"` | `laco_do_while` |
| 22 | `comando_leitura` | `"read" "(" identificador ")" ";"` | `comando_leitura` |
| 23 | `comando_escrita` | `"write" "(" expressao ")" ";"` | `comando_escrita` |
| 24 | `comando_retorno` | `"return" [expressao] ";"` | `comando_retorno` |
| 25 | `chamada_comando` | `chamada_funcao ";"` | `chamada_comando` |
| 26 | `chamada_funcao` | `identificador "(" [lista_argumentos] ")"` | `chamada_funcao` |
| 27 | `lista_argumentos` | `expressao { "," expressao }` | `lista_argumentos` |
| 28 | `expressao` | `expressao op_binario expressao \| ("-" \| "!" \| "~") expressao \| "(" expressao ")" \| chamada_funcao \| identificador \| literal` | `expressao` |

**Mudanças de gramática em relação ao Trabalho 2:**

- `expressao` deixou de ser uma cascata de seis não-terminais e virou **uma única regra
  recursiva**, com a precedência resolvida pelas diretivas `%left`/`%right` (seção 3.3).
  As 7 regras antigas (23 a 30) colapsaram na regra 28.
- `cabecalho_funcao` foi extraído de `declaracao_funcao` para que a função entre na
  tabela de símbolos **antes** do corpo ser analisado (seção 4.3, R3).
- `atribuicao_simples` e `incremento` foram separados de `atribuicao` e
  `comando_incremento` (que incluíam o `;`), para poderem ser reaproveitados dentro do
  `for` sem duplicação de código — no Trabalho 2 o passo do `for` era código copiado.
- O `else if` encadeado passou a ser aceito (`"else" condicional`).
- Foram acrescentados o comando `break` e o comando vazio `;`.

### 3.3 Precedência e associatividade

Este bloco de `trab_1.y` substitui toda a cascata de regras de expressão do Trabalho 2.
Os operadores aparecem do **menor para o maior** nível de prioridade:

```
%left  <tok> TK_OU                                  /* ||            */
%left  <tok> TK_E                                   /* &&            */
%left  <tok> '|'
%left  <tok> '^'
%left  <tok> '&'
%left  <tok> TK_IGUAL TK_DIFERENTE                  /* ==  !=        */
%left  <tok> '<' '>' TK_MENOR_IGUAL TK_MAIOR_IGUAL  /* <  >  <=  >=  */
%left  <tok> TK_SHL TK_SHR                          /* <<  >>        */
%left  <tok> '+' '-'
%left  <tok> '*' '/'
%right UNARIO                                       /* -x  !x  ~x    */
```

Com isso, `a + b * 2 > 10 && c` é agrupado como `((a + (b * 2)) > 10) && c` sem que
nenhuma regra precise ser escrita para isso. O pseudo-token `UNARIO` dá ao menos unário
prioridade máxima através da marca `%prec`:

```
| '-' expressao %prec UNARIO
```

### 3.4 Transporte dos atributos: `%union`

O valor semântico de cada símbolo da gramática é uma união de dois tipos — os atributos
léxicos de um terminal e o nó de árvore (com os atributos semânticos) de um
não-terminal:

```c
%union {
    InfoToken  tok;   /* atributos lexicos de um terminal */
    NoAST     *no;    /* raiz da subarvore com os atributos sintetizados */
}
```

```c
%type <no>  programa lista_imports declaracao_biblioteca lista_funcoes
%type <no>  declaracao_funcao cabecalho_funcao opt_def
/* ... */
%type <tok> palavra_tipo operador_atribuicao
```

### 3.5 Recuperação de erros sintáticos

A recuperação usa o token especial `error` do yacc, em duas produções complementares:

```
comando
    /* recuperacao de erro: descarta a entrada ate o proximo ';' */
    : error ';'            { $$ = no_criar("COMANDO_COM_ERRO", linha_token); }
    ;

bloco
    : '{' lista_comandos '}'
      { $$ = $2; }
    /* recuperacao: quando o erro nao termina em ';', o bloco e fechado em '}' */
    | '{' lista_comandos error '}'
      { $$ = $2; no_add_filho($$, no_criar("COMANDO_COM_ERRO", linha_token)); }
    ;
```

Ao detectar um erro, o parser desempilha até um estado em que `error` possa ser
empilhado e então **descarta tokens até encontrar um `;` ou um `}`** — isto é,
exatamente o modo pânico do Trabalho 2, agora obtido declarativamente. A combinação das
duas produções é o que permite que o `fonte2.txt`, com 4 erros sintáticos espalhados,
seja analisado **até a última linha**, sem que o parser aborte.

O bison ainda suprime mensagens durante os três tokens seguintes a um erro, o que evita
a enxurrada de mensagens derivadas de um único problema real (no Trabalho 2 um mesmo
`if` malformado chegava a gerar três mensagens).

As mensagens do bison são traduzidas para o português antes de serem registradas:

```c
void yyerror(const char *mensagem) {
    char detalhe[180];

    if (n_erros_sintaticos >= MAX_ERROS_SINTATICOS) return;

    traduzir_mensagem(mensagem, detalhe, sizeof(detalhe));
    snprintf(erros_sintaticos[n_erros_sintaticos], sizeof(erros_sintaticos[0]),
             "Erro sintatico (L:%d): %s", linha_token, detalhe);
    n_erros_sintaticos++;
}
```

A diretiva `%error-verbose` faz o bison informar o token encontrado e os esperados; a
função `traduzir_mensagem()` converte `syntax error, unexpected X, expecting Y` em
`encontrado X, esperado Y`, e `trocar_fim_de_arquivo()` troca o marcador `$end` por
"fim do arquivo". Os nomes dos tokens que aparecem nas mensagens vêm dos apelidos
declarados junto a eles:

```c
%token <tok> TK_IF     "if"
%token <tok> TK_ID     "identificador"
%token TK_MENOR_IGUAL  "<="
```

Resultado típico:

```
Erro sintatico (L:40): encontrado '}', esperado ';'
```

Conforme a especificação, para erros sintáticos **a linha já é suficiente**; a linha
informada é a do token que o parser estava lendo (`linha_token`, atualizado pelo
scanner a cada token entregue).

### 3.6 A árvore sintática

A árvore gerada no Trabalho 2 era uma **árvore de análise concreta**: incluía como
folhas todos os sinais de pontuação (`;`, `(`, `)`, `{`, `}`, `,`). No Trabalho 3 ela
passou a ser uma **árvore sintática abstrata**: a pontuação é descartada e o operador
vira parte do rótulo do nó. A árvore ficou cerca de 40 % menor e muito mais legível, e
continua anotada com os atributos semânticos calculados:

```
            |-- LACO_WHILE
            |   |-- OPERACAO_RELACIONAL (<=)  {tipo: bool}
            |   |   |-- contador  {tipo: int}
            |   |   \-- 10  {tipo: int}
            |   \-- BLOCO
            |       |-- ATRIBUICAO (=)  {tipo: int}
            |       |   |-- total
            |       |   \-- CHAMADA_FUNCAO (soma)  {tipo: int}
            |       |       \-- LISTA_ARGUMENTOS
            |       |           |-- total  {tipo: int}
            |       |           \-- contador  {tipo: int}
            |       \-- INCREMENTO (++)  {tipo: int}
            |           \-- contador
```

A anotação `{tipo: ...}` é a evidência direta da gramática de atributos em
funcionamento: cada nó exibe o valor do seu atributo sintetizado `tipo`.

---

## 4. Etapa Semântica

### 4.1 Estratégia de implementação

A análise semântica é uma **tradução dirigida pela sintaxe**: as ações semânticas estão
escritas entre chaves logo após cada produção de `trab_1.y` e são executadas pelo
`yyparse()` no momento em que a produção é reduzida. Os cálculos de tipo e o registro
dos erros ficam isolados em `semantica.c`, e os atributos de cada identificador ficam em
`tabela_simbolos.c`. Cada módulo tem uma responsabilidade só:

| Módulo | Responsabilidade |
|---|---|
| `trab_1.y` | *Quando* cada atributo é calculado e *qual* regra semântica se aplica |
| `semantica.c` | *Como* os tipos se combinam e se são compatíveis; registro dos erros |
| `tabela_simbolos.c` | *Onde* os atributos dos identificadores ficam guardados |
| `arvore.c` | Transporte dos atributos entre as regras (campos do nó) |

### 4.2 Atributos definidos

A gramática de atributos calcula **quatro famílias de atributos** — bem acima do mínimo
de dois exigido pela especificação —, divididas entre sintetizados e herdados.

#### (a) Atributos **sintetizados** (sobem na árvore)

Materializados nos campos do nó (`arvore.h`):

```c
typedef struct NoAST {
    char   rotulo[160];
    char   tipo[20];      /* atributo sintetizado: tipo da construcao          */
    int    linha;
    int    eh_constante;  /* atributo sintetizado: e uma constante conhecida?  */
    double valor;         /* atributo sintetizado: valor dessa constante       */
    struct NoAST *filhos[MAX_FILHOS];
    int    n_filhos;      /* em lista_argumentos: o numero de argumentos       */
} NoAST;
```

| Atributo | Significado | Nasce em | É usado por |
|---|---|---|---|
| `tipo` | tipo da expressão/declaração | literais e identificadores | todas as regras de verificação de tipo |
| `eh_constante` / `valor` | a subexpressão é constante e qual é seu valor | literais numéricos | detecção de **divisão por zero** |
| `n_filhos` | número de argumentos de uma chamada | `lista_argumentos` | conferência da assinatura da função |

#### (b) Atributos **herdados** (descem na árvore)

No yacc, um atributo herdado é implementado por **ação intermediária** (*mid-rule
action*) ou por variável de contexto preenchida por um não-terminal reduzido antes dos
irmãos à direita. As duas formas aparecem no trabalho:

```c
/* trab_1.y — contexto da funcao e dos lacos */
static char funcao_atual[MAX_NOME]   = "";
static char tipo_retorno_atual[20]   = "";
static int  funcao_tem_retorno       = 0;
static int  profundidade_laco        = 0;
```

| Atributo herdado | Quem define | Quem consome |
|---|---|---|
| `tipo_retorno_atual` | `cabecalho_funcao` | `comando_retorno`, `finalizar_funcao` |
| `funcao_atual` | `cabecalho_funcao` | `parametro` (monta a assinatura), mensagens de erro |
| escopo atual | `tabela_simbolos_abrir_escopo()` em `cabecalho_funcao` | toda busca/declaração de identificador |
| `profundidade_laco` | ação intermediária de `laco_while`, `laco_for`, `laco_do_while` | `comando → "break" ";"` |
| tipo declarado | `tipo` (reduzido antes do resto) | `declaracao_variavel`, `parametro` |

#### (c) Atributos de identificador (tabela de símbolos)

| Atributo | Significado | Calculado em |
|---|---|---|
| `tipo` | tipo da variável ou tipo de retorno da função | regras de declaração |
| `categoria` | `variavel`, `parametro` ou `funcao` | regra que declara |
| `escopo` | `global` ou nome da função | herdado do escopo aberto |
| `linha_decl` | linha da declaração (usada nas mensagens de redeclaração) | regras de declaração |
| `inicializada` | já recebeu algum valor? | inicialização, atribuição e `read` |
| `ocorrencias` | quantas vezes é usado | cada uso |
| `n_parametros` / `tipos_parametros[]` | assinatura da função | `parametro` |

### 4.3 Regras da gramática de atributos e os trechos de código correspondentes

Notação: `↑` = atributo sintetizado, `↓` = atributo herdado.

---

**R1. `tipo → "int" | "float" | … | "void"`**

> `tipo.tipo ↑ := lexema`

```c
tipo
    : palavra_tipo
      {
        $$ = no_criar($1.lexema, $1.linha);
        no_set_tipo($$, $1.lexema);
      }
    ;
```

---

**R2. `expressao → identificador`**

> se `identificador` ∉ tabela ⇒ **erro: variável não declarada**
> se é função ⇒ **erro: uso indevido de função**
> se `¬inicializada` ⇒ **erro: variável não inicializada**
> senão `expressao.tipo ↑ := tabela[identificador].tipo`, `ocorrencias += 1`

```c
static const char* usar_identificador(const char *nome, int linha) {
    Simbolo *s = tabela_simbolos_buscar(nome);

    if (!s) {
        semantica_erro(linha, "Variavel nao declarada",
                       "identificador '%s' usado sem declaracao previa", nome);
        return "indefinido";
    }
    if (s->categoria == CAT_FUNCAO) {
        semantica_erro(linha, "Uso indevido de funcao",
                       "'%s' e uma funcao e precisa ser chamada com '()'", nome);
        return "indefinido";
    }
    if (!s->inicializada && !s->avisado) {
        semantica_erro(linha, "Variavel nao inicializada",
                       "'%s' e lido antes de receber um valor", nome);
        s->avisado = 1;   /* evita repetir o mesmo erro a cada uso */
    }

    s->ocorrencias++;
    return s->tipo;
}
```

```c
    | TK_ID
      {
        $$ = folha($1);
        no_set_tipo($$, usar_identificador($1.lexema, $1.linha));
      }
```

---

**R3. `expressao → literal`**

> `expressao.tipo ↑ :=` tipo da classe léxica
> `expressao.eh_constante ↑ := verdadeiro`, `expressao.valor ↑ :=` valor do literal

```c
    | TK_LIT_INT
      {
        $$ = folha($1);
        no_set_tipo($$, "int");
        no_set_constante($$, atof($1.lexema));
      }
    | TK_LIT_FLOAT
      {
        $$ = folha($1);
        no_set_tipo($$, "float");
        no_set_constante($$, atof($1.lexema));
      }
    | TK_LIT_STRING  { $$ = folha($1); no_set_tipo($$, "string"); }
    | TK_LIT_CHAR    { $$ = folha($1); no_set_tipo($$, "char");   }
```

---

**R4. `expressao → expressao op expressao`** (regra 28, todos os operadores binários)

> `expressao.tipo ↑ := regra_de_tipos(categoria(op), esq.tipo ↑, dir.tipo ↑)`
> se `op = "/"` e `dir.eh_constante ↑` e `dir.valor ↑ = 0` ⇒ **erro: divisão por zero**
> se ambos constantes ⇒ `expressao.valor ↑ := esq.valor op dir.valor`

Todas as 17 alternativas binárias chamam a mesma função auxiliar, o que mantém as ações
com uma linha cada:

```c
expressao
    : expressao TK_OU expressao   { $$ = operacao_binaria("OPERACAO_LOGICA",     "logica",     $1, $2, $3); }
    | expressao '+' expressao     { $$ = operacao_binaria("OPERACAO_ARITMETICA", "aritmetica", $1, $2, $3); }
    | expressao '/' expressao     { $$ = operacao_binaria("OPERACAO_ARITMETICA", "aritmetica", $1, $2, $3); }
    /* ... */
```

```c
static NoAST* operacao_binaria(const char *base, const char *categoria,
                               NoAST *esquerda, InfoToken operador, NoAST *direita) {
    NoAST *no = no_rotulado(base, operador.lexema, operador.linha);

    no_add_filho(no, esquerda);
    no_add_filho(no, direita);
    no_set_tipo(no, semantica_tipo_operacao(categoria, esquerda->tipo, operador.lexema,
                                            direita->tipo, operador.linha));

    if (strcmp(operador.lexema, "/") == 0 && direita->eh_constante && direita->valor == 0.0) {
        semantica_erro(operador.linha, "Divisao por zero",
                       "o divisor da expressao e a constante zero");
    }
    if (strcmp(categoria, "aritmetica") == 0 && esquerda->eh_constante && direita->eh_constante) {
        no_set_constante(no, calcular_constante(esquerda->valor, operador.lexema, direita->valor));
    }
    return no;
}
```

A propagação de `eh_constante`/`valor` é o que permite detectar também
`valor / (5 - 5)`, e não apenas o literal `0` escrito diretamente.

---

**R5. `cabecalho_funcao → ["def"] tipo identificador "("`**

> declara a função na tabela (categoria = função, `tipo` = tipo de retorno)
> se o nome já existe ⇒ **erro: redeclaração de função**
> define `funcao_atual ↓`, `tipo_retorno_atual ↓` e **abre o escopo** da função

Este é o ponto onde o **atributo herdado nasce**. O cabeçalho foi separado em um
não-terminal próprio exatamente para ser reduzido **antes** dos parâmetros e do corpo —
é assim que a função já está na tabela quando o corpo (que pode chamá-la
recursivamente) é analisado:

```c
cabecalho_funcao
    : opt_def tipo TK_ID '('
      {
        NoAST *no = no_rotulado("DECLARACAO_FUNCAO", $3.lexema, $3.linha);

        no_set_tipo(no, $2->tipo);
        no_add_filho(no, $1);
        no_add_filho(no, $2);

        if (tabela_simbolos_declarar($3.lexema, $2->tipo, CAT_FUNCAO, $3.linha) == NULL) {
            Simbolo *existente = tabela_simbolos_buscar($3.lexema);
            semantica_erro($3.linha, "Redeclaracao de funcao",
                           "'%s' ja foi declarado na linha %d",
                           $3.lexema, existente ? existente->linha_decl : 0);
        }

        strncpy(funcao_atual, $3.lexema, sizeof(funcao_atual) - 1);
        funcao_atual[sizeof(funcao_atual) - 1] = '\0';
        strncpy(tipo_retorno_atual, $2->tipo, sizeof(tipo_retorno_atual) - 1);
        tipo_retorno_atual[sizeof(tipo_retorno_atual) - 1] = '\0';
        funcao_tem_retorno = 0;
        tabela_simbolos_abrir_escopo($3.lexema);

        $$ = no;
      }
    ;
```

---

**R6. `parametro → tipo identificador`**

> declara o parâmetro no escopo da função (`categoria = parametro`, `inicializada = sim`)
> acrescenta `tipo.tipo ↑` à assinatura de `funcao_atual ↓`
> se `tipo.tipo ↑ = void` ⇒ **erro: tipo inválido em parâmetro**

```c
parametro
    : tipo TK_ID
      {
        $$ = no_rotulado("PARAMETRO", $2.lexema, $2.linha);
        no_set_tipo($$, $1->tipo);
        no_add_filho($$, $1);

        if (tabela_simbolos_declarar($2.lexema, $1->tipo, CAT_PARAMETRO, $2.linha) == NULL) {
            semantica_erro($2.linha, "Redeclaracao de parametro",
                           "o parametro '%s' aparece duas vezes na funcao '%s'",
                           $2.lexema, funcao_atual);
        }
        if (strcmp($1->tipo, "void") == 0) {
            semantica_erro($2.linha, "Tipo invalido em parametro",
                           "o parametro '%s' nao pode ser do tipo void", $2.lexema);
        }
        tabela_simbolos_add_parametro(funcao_atual, $1->tipo);
      }
    ;
```

---

**R7. `declaracao_funcao → cabecalho_funcao [parametros] ")" bloco`**

> se `tipo_retorno_atual ↓ ≠ void` e não houve `return` ⇒ **erro: função sem retorno**
> fecha o escopo da função

```c
declaracao_funcao
    : cabecalho_funcao parametros_opt ')' bloco
      {
        $$ = $1;
        no_add_filho($$, $2);
        no_add_filho($$, $4);
        finalizar_funcao($4->linha);
      }
    ;
```

```c
static void finalizar_funcao(int linha) {
    if (funcao_atual[0] && tipo_retorno_atual[0] &&
        strcmp(tipo_retorno_atual, "void") != 0 &&
        strcmp(tipo_retorno_atual, "indefinido") != 0 && !funcao_tem_retorno) {
        semantica_erro(linha, "Funcao sem retorno",
                       "funcao '%s' e do tipo '%s' mas nao possui comando return",
                       funcao_atual, tipo_retorno_atual);
    }
    tabela_simbolos_fechar_escopo();
    funcao_atual[0] = '\0';
    tipo_retorno_atual[0] = '\0';
    funcao_tem_retorno = 0;
}
```

---

**R8. `declaracao_variavel → tipo identificador "=" expressao ";"`**

> declara a variável; se já existe **no mesmo escopo** ⇒ **erro: redeclaração**
> `tipo.tipo ↑` é herdado pela expressão: se `¬compatível(tipo.tipo, expressao.tipo ↑)`
> ⇒ **erro: tipo incompatível em atribuição**
> `inicializada := verdadeiro`

```c
    | tipo TK_ID '=' expressao ';'
      {
        $$ = no_rotulado("DECLARACAO_VARIAVEL", $2.lexema, $2.linha);
        no_set_tipo($$, $1->tipo);
        no_add_filho($$, $1);
        no_add_filho($$, $4);

        if (strcmp($1->tipo, "void") == 0) {
            semantica_erro($2.linha, "Tipo invalido em declaracao",
                           "a variavel '%s' nao pode ser do tipo void", $2.lexema);
        }
        if (tabela_simbolos_declarar($2.lexema, $1->tipo, CAT_VARIAVEL, $2.linha) == NULL) {
            Simbolo *existente = tabela_simbolos_buscar_escopo_atual($2.lexema);
            semantica_erro($2.linha, "Redeclaracao de variavel",
                           "'%s' ja foi declarado na linha %d",
                           $2.lexema, existente ? existente->linha_decl : 0);
        }
        verificar_atribuicao($1->tipo, $4->tipo, $2.lexema, $2.linha);
        tabela_simbolos_marcar_inicializada($2.lexema);
      }
```

---

**R9. `atribuicao_simples → identificador operador_atribuicao expressao`**

> o destino precisa existir e não ser uma função
> `tipo_destino ↓ := tabela[identificador].tipo`
> se `op ≠ "="` e `¬inicializada` ⇒ **erro: variável não inicializada** (pois `+=` lê antes de escrever)
> se `¬compatível(tipo_destino ↓, expressao.tipo ↑)` ⇒ **erro: tipo incompatível em atribuição**
> `inicializada := verdadeiro`

```c
atribuicao_simples
    : TK_ID operador_atribuicao expressao
      {
        Simbolo *destino = tabela_simbolos_buscar($1.lexema);
        const char *tipo_destino = "indefinido";

        $$ = no_rotulado("ATRIBUICAO", $2.lexema, $1.linha);
        no_add_filho($$, folha($1));
        no_add_filho($$, $3);

        if (!destino) {
            semantica_erro($1.linha, "Variavel nao declarada",
                           "identificador '%s' usado sem declaracao previa", $1.lexema);
        } else if (destino->categoria == CAT_FUNCAO) {
            semantica_erro($1.linha, "Destino invalido em atribuicao",
                           "'%s' e uma funcao e nao pode receber um valor", $1.lexema);
        } else {
            tipo_destino = destino->tipo;
            destino->ocorrencias++;

            /* "+=", "-=", "*=" e "/=" leem a variavel antes de escrever nela */
            if (strcmp($2.lexema, "=") != 0 && !destino->inicializada && !destino->avisado) {
                semantica_erro($1.linha, "Variavel nao inicializada",
                               "'%s' e usado no operador '%s' antes de receber um valor",
                               $1.lexema, $2.lexema);
                destino->avisado = 1;
            }
            verificar_atribuicao(tipo_destino, $3->tipo, $1.lexema, $1.linha);
            destino->inicializada = 1;
        }
        no_set_tipo($$, tipo_destino);
      }
    ;
```

---

**R10. `chamada_funcao → identificador "(" [lista_argumentos] ")"`**

> se ∉ tabela ⇒ **erro: função não declarada**
> se `categoria ≠ funcao` ⇒ **erro: identificador não é função**
> se `n_parametros ≠ lista_argumentos.n_filhos ↑` ⇒ **erro: número de argumentos incompatível**
> para cada `i`: se `¬compatível(tipos_parametros[i], arg[i].tipo ↑)` ⇒ **erro: tipo de argumento incompatível**
> `chamada_funcao.tipo ↑ := tipo de retorno da função`

```c
chamada_funcao
    : TK_ID '(' argumentos_opt ')'
      {
        Simbolo *f = tabela_simbolos_buscar($1.lexema);

        $$ = no_rotulado("CHAMADA_FUNCAO", $1.lexema, $1.linha);
        no_add_filho($$, $3);
        no_set_tipo($$, "indefinido");

        if (!f) {
            semantica_erro($1.linha, "Funcao nao declarada",
                           "funcao '%s' nao foi declarada", $1.lexema);
        } else if (f->categoria != CAT_FUNCAO) {
            semantica_erro($1.linha, "Identificador nao e funcao",
                           "'%s' foi declarado como variavel do tipo '%s' e nao pode ser chamado",
                           $1.lexema, f->tipo);
        } else {
            f->ocorrencias++;
            no_set_tipo($$, f->tipo);

            if (f->n_parametros != $3->n_filhos) {
                semantica_erro($1.linha, "Numero de argumentos incompativel",
                               "funcao '%s' espera %d argumento(s), mas recebeu %d",
                               $1.lexema, f->n_parametros, $3->n_filhos);
            } else {
                int i;
                for (i = 0; i < $3->n_filhos; i++) {
                    if (!semantica_tipos_compativeis(f->tipos_parametros[i], $3->filhos[i]->tipo)) {
                        semantica_erro($1.linha, "Tipo de argumento incompativel",
                                       "argumento %d de '%s' espera tipo '%s', mas recebeu '%s'",
                                       i + 1, $1.lexema, f->tipos_parametros[i],
                                       $3->filhos[i]->tipo);
                    }
                }
            }
        }
      }
    ;
```

O atributo `n_filhos ↑` da `lista_argumentos` funciona como contador de argumentos: a
lista é construída sem nós de pontuação, de modo que cada filho é exatamente um
argumento.

---

**R11. `comando_retorno → "return" [expressao] ";"`**

> compara `expressao.tipo ↑` com o atributo herdado `tipo_retorno_atual ↓`
> `return;` em função não-`void` ⇒ **erro**; `return expr;` em função `void` ⇒ **erro**
> marca `funcao_tem_retorno ↑` (consumido por R7)

```c
    | TK_RETURN expressao ';'
      {
        $$ = no_regra("COMANDO_RETORNO", $1.linha, 1, $2);
        no_set_tipo($$, $2->tipo);
        funcao_tem_retorno = 1;

        if (funcao_atual[0]) {
            if (strcmp(tipo_retorno_atual, "void") == 0) {
                semantica_erro($1.linha, "Tipo de retorno incompativel",
                               "funcao '%s' e do tipo void e nao pode retornar um valor",
                               funcao_atual);
            } else if (!semantica_tipos_compativeis(tipo_retorno_atual, $2->tipo)) {
                semantica_erro($1.linha, "Tipo de retorno incompativel",
                               "funcao '%s' deve retornar '%s', mas a expressao e do tipo '%s'",
                               funcao_atual, tipo_retorno_atual, $2->tipo);
            }
        }
      }
```

---

**R12. `laco_while → "while" "(" expressao ")" bloco`** (e os demais laços)

> `profundidade_laco ↓ += 1` **antes** de analisar o corpo, `-= 1` ao sair
> se `¬pode_ser_condicao(expressao.tipo ↑)` ⇒ **erro: condição inválida**

A ação intermediária `{ profundidade_laco++; }` é executada assim que o `)` é empilhado,
isto é, **antes** da redução do `bloco`. É o mecanismo do yacc para atributos herdados:

```c
laco_while
    : TK_WHILE '(' expressao ')' { profundidade_laco++; } bloco
      {
        $$ = no_regra("LACO_WHILE", $1.linha, 2, $3, $6);
        verificar_condicao($3, "while");
        profundidade_laco--;
      }
    ;
```

---

**R13. `comando → "break" ";"`**

> se `profundidade_laco ↓ = 0` ⇒ **erro: break fora de laço**

```c
    | TK_BREAK ';'
      {
        $$ = no_criar("COMANDO_BREAK", $1.linha);
        if (profundidade_laco == 0) {
            semantica_erro($1.linha, "Comando break fora de laco",
                           "'break' so pode aparecer dentro de while, for ou do-while");
        }
      }
```

---

**R14. `comando_leitura → "read" "(" identificador ")" ";"`**

> o identificador precisa existir e ser variável
> `inicializada := verdadeiro` (ler é escrever na variável)

```c
comando_leitura
    : TK_READ '(' TK_ID ')' ';'
      {
        Simbolo *destino = tabela_simbolos_buscar($3.lexema);

        $$ = no_regra("COMANDO_LEITURA", $1.linha, 1, folha($3));

        if (!destino || destino->categoria == CAT_FUNCAO) {
            semantica_erro($3.linha, "Variavel nao declarada",
                           "'%s' nao e uma variavel valida para leitura", $3.lexema);
            no_set_tipo($$, "indefinido");
        } else {
            destino->ocorrencias++;
            destino->inicializada = 1;
            no_set_tipo($$, destino->tipo);
        }
      }
    ;
```

---

**R15. `incremento → identificador ("++" | "--")`**

> reaproveita a regra aritmética: `x++` equivale a `x + 1`

```c
incremento
    : TK_ID TK_INCR
      {
        $$ = no_rotulado("INCREMENTO", "++", $1.linha);
        no_add_filho($$, folha($1));
        no_set_tipo($$, semantica_tipo_operacao("aritmetica",
                        usar_identificador($1.lexema, $1.linha), "++", "int", $1.linha));
      }
```

### 4.4 Regras de compatibilidade de tipos

Implementadas em `semantica.c`. Os tipos são agrupados em: **inteiros** (`int`, `long`),
**reais** (`float`, `double`), **numéricos** (a união dos dois) e os demais (`bool`,
`char`, `string`, `void`).

```c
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
```

| Operação | Operandos aceitos | Tipo sintetizado |
|---|---|---|
| Aritmética (`+ - * /`, `++`, `--`) | ambos numéricos | `float` se algum for real, senão `int` |
| Relacional (`== != > < >= <=`) | ambos numéricos **ou** tipos idênticos | `bool` |
| Lógica (`&&`, `\|\|`, `!`) | numéricos ou `bool` | `bool` |
| Bit a bit (`& \| ^ ~ << >>`) | ambos inteiros | `int` |
| Atribuição | tipos iguais ou coerção numérica | tipo do destino |
| Condição de `if`/`while`/`for`/`do` | numérico ou `bool` | — |

**Contenção de erros em cascata:** quando um operando já tem tipo `indefinido`
(resultado de um erro anterior, como o uso de uma variável não declarada), a regra é
suspensa e o resultado continua `indefinido`, sem gerar um segundo erro. Isso evita que
um único problema real produza dezenas de mensagens derivadas — prática recomendada por
Louden (2004, cap. 6) para relatórios de erro legíveis.

### 4.5 Erros semânticos detectados

Os casos cobertos foram escolhidos entre os erros semânticos mais frequentes em
linguagens populares (`ReferenceError` do JavaScript, `NameError` e
`UnboundLocalError` do Python, *incompatible types*, *cannot find symbol* e
*missing return statement* do Java, *too few arguments* e *division by zero* do C):

| # | Tipo de erro | Exemplo que o dispara |
|---|---|---|
| 1 | Variável não declarada | `resultado = 10;` sem declarar `resultado` |
| 2 | Variável não inicializada | `float taxa; write(taxa);` |
| 3 | Redeclaração de variável (no mesmo escopo) | `int valor = 10; int valor = 99;` |
| 4 | Redeclaração de função / de parâmetro | duas funções com o mesmo nome |
| 5 | Função não declarada | `somar(valor, 2);` sem declarar `somar` |
| 6 | Identificador não é função / uso indevido de função | `a(2);` com `a` variável; `x = soma;` |
| 7 | Número de argumentos incompatível | `dobro(valor, 3)` quando `dobro` tem 1 parâmetro |
| 8 | Tipo de argumento incompatível | `dobro(nome)` com `nome` do tipo `string` |
| 9 | Tipo incompatível em atribuição | `int valor; valor = nome;` |
| 10 | Tipo incompatível em operação aritmética / comparação / lógica / bit a bit | `valor + nome`, `nome > valor`, `taxa & 1` |
| 11 | Tipo de retorno incompatível | `return "texto";` em função `int`; `return 5;` em função `void`; `return;` em função `int` |
| 12 | Função sem retorno | função `float` cujo corpo não tem `return` |
| 13 | Divisão por zero | `valor / 0`, `valor / (5 - 5)` |
| 14 | `break` fora de laço | `break;` no corpo de uma função, sem laço em volta |
| 15 | Tipo inválido em declaração/parâmetro | `void x;`, `int f(void a)` |
| 16 | Condição inválida | `if (nome) { ... }` com `nome` do tipo `string` |
| 17 | Uso de valor `void` | `x = imprime();` com `imprime` do tipo `void` |

Formato da mensagem (com **tipo do erro** e **linha**, como pede a especificação):

```
Erro semantico [Tipo incompativel em atribuicao] (L:22): nao e possivel atribuir
valor do tipo 'string' a 'valor', do tipo 'int'
```

### 4.6 Avisos semânticos

Além dos erros, o compilador emite **avisos** para situações suspeitas que não impedem a
compilação. Eles são contados e impressos separadamente, de modo que **não afetam** a
decisão de gerar a árvore sintática:

```c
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
```

Esse aviso é o uso prático do atributo `ocorrencias`: ele percorre a tabela já completa,
depois do `yyparse()`, e aponta todo identificador declarado com contagem de usos zero
(com exceção da `main`, que nunca é chamada pelo próprio programa).

---

## 5. Tabela de Símbolos

### 5.1 Estrutura

A tabela foi estendida no Trabalho 3 para comportar os atributos da gramática de
atributos — em especial **escopo** e **inicializada**, que não existiam no Trabalho 2
(`tabela_simbolos.h`):

```c
typedef enum { CAT_VARIAVEL, CAT_PARAMETRO, CAT_FUNCAO } CategoriaSimbolo;

typedef struct {
    char   nome[MAX_NOME];
    char   tipo[20];                 /* tipo da variavel ou tipo de retorno da funcao */
    char   escopo[MAX_NOME];         /* "global" ou o nome da funcao que a declarou   */
    CategoriaSimbolo categoria;
    int    linha_decl;               /* linha da declaracao                           */
    int    ocorrencias;              /* quantos usos (fora da declaracao)             */
    int    inicializada;             /* 1 quando ja recebeu algum valor               */
    int    avisado;                  /* 1 quando o uso sem inicializacao ja foi reportado */
    int    ativo;                    /* 1 enquanto o escopo da declaracao estiver aberto  */
    int    n_parametros;                          /* apenas para funcoes */
    char   tipos_parametros[MAX_PARAMETROS][20];  /* assinatura da funcao */
} Simbolo;
```

### 5.2 Escopos

**Novidade do Trabalho 3.** A tabela do Trabalho 2 era plana: duas variáveis homônimas
em funções diferentes eram tratadas como redeclaração. Agora cada função abre um escopo
próprio. O ponto delicado é que a tabela **final precisa ser impressa por completo** —
então fechar um escopo não remove os símbolos, apenas os marca como inativos:

```c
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
```

A detecção de redeclaração usa a busca **restrita ao escopo corrente**
(`tabela_simbolos_buscar_escopo_atual`), e é um efeito direto da própria inserção:
`tabela_simbolos_declarar()` devolve `NULL` quando o nome já existe no escopo.

| Operação | Função | Usada por |
|---|---|---|
| Abrir/fechar escopo | `tabela_simbolos_abrir_escopo` / `_fechar_escopo` | R5, R7 |
| Declarar identificador | `tabela_simbolos_declarar` | R5, R6, R8 |
| Registrar parâmetro na assinatura | `tabela_simbolos_add_parametro` | R6 |
| Consultar (declarado? qual tipo?) | `tabela_simbolos_buscar` | R2, R9, R10, R14 |
| Consultar no escopo atual (redeclaração) | `tabela_simbolos_buscar_escopo_atual` | R8 |
| Marcar inicialização | `tabela_simbolos_marcar_inicializada` | R8, R9, R14 |
| Apontar não utilizados | `tabela_simbolos_avisar_nao_usados` | pós-análise |

### 5.3 Tabela final do `fonte1.txt` (programa correto)

```
=========== TABELA 2: TABELA DE SIMBOLOS ===========
Nome             | Categoria  | Tipo       | Escopo     | Linha | Inic. | Ocorrencias | Parametros
-----------------+------------+------------+------------+-------+-------+-------------+---------------------
soma             | funcao     | int        | global     | 4     | -     | 1           | int, int
a                | parametro  | int        | soma       | 4     | sim   | 1           | -
b                | parametro  | int        | soma       | 4     | sim   | 1           | -
media            | funcao     | float      | global     | 8     | -     | 1           | float, float
nota1            | parametro  | float      | media      | 8     | sim   | 1           | -
nota2            | parametro  | float      | media      | 8     | sim   | 1           | -
resultado        | variavel   | float      | media      | 9     | sim   | 1           | -
main             | funcao     | int        | global     | 13    | -     | 0           | (vazio)
contador         | variavel   | int        | main       | 14    | sim   | 3           | -
total            | variavel   | int        | main       | 15    | sim   | 3           | -
valor            | variavel   | float      | main       | 16    | sim   | 2           | -
media_final      | variavel   | float      | main       | 17    | sim   | 2           | -
```

Leitura da tabela: `soma` é uma **função** global que retorna `int` e cuja assinatura é
`(int, int)` — foi essa assinatura, registrada pela regra R6, que permitiu validar a
chamada `soma(total, contador)` na linha 21. `resultado` é uma variável `float` que
pertence ao **escopo da função `media`**, e não ao escopo global. A coluna `Inic.`
mostra "-" para funções, porque o atributo só faz sentido para variáveis.

### 5.4 Tabela final do `fonte2.txt` (programa com erros)

```
=========== TABELA 2: TABELA DE SIMBOLOS ===========
Nome             | Categoria  | Tipo       | Escopo     | Linha | Inic. | Ocorrencias | Parametros
-----------------+------------+------------+------------+-------+-------+-------------+---------------------
dobro            | funcao     | int        | global     | 4     | -     | 2           | int
n                | parametro  | int        | dobro      | 4     | sim   | 1           | -
semRetorno       | funcao     | float      | global     | 9     | -     | 0           | int, int
a                | parametro  | int        | semRetorno | 9     | sim   | 1           | -
b                | parametro  | int        | semRetorno | 9     | sim   | 1           | -
parcial          | variavel   | int        | semRetorno | 10    | sim   | 0           | -
main             | funcao     | int        | global     | 13    | -     | 0           | (vazio)
valor            | variavel   | int        | main       | 14    | sim   | 14          | -
taxa             | variavel   | float      | main       | 15    | nao   | 1           | -
nome             | variavel   | string     | main       | 16    | sim   | 2           | -
```

Como a tabela explica os erros:

- `resultado` e `somar` **não aparecem**: foram usados sem nunca terem sido declarados,
  e é justamente por não estarem na tabela que os erros 1 e 5 foram emitidos.
- `taxa` aparece com `Inic. = nao`: foi declarada sem valor inicial e lida logo em
  seguida, o que gerou o erro "Variável não inicializada".
- O segundo `int valor` (linha 19) **não gerou uma nova linha** — gerou o erro de
  redeclaração, porque `valor` já existia no escopo `main`.
- `semRetorno` e `parcial` estão com `Ocorrencias = 0`, o que produziu os dois avisos de
  identificador declarado e não utilizado.
- Note que `a` e `b` de `semRetorno` convivem com os nomes de outras funções sem
  conflito, graças aos escopos.

---

## 6. Tratamento de erros e demonstração

### 6.1 Saída de tela para o `fonte1.txt` (programa correto)

```
Processando analise lexica...
Processando analise sintatica e semantica...
Arvore sintatica gravada em: arvores_fonte1.txt

--------- RESUMO DA ANALISE ---------
Erros lexicos....: 0
Erros sintaticos.: 0
Erros semanticos.: 0
-------------------------------------
CONCLUIDO!
Verifique o arquivo: saida_fonte1.txt
```

Como não houve erro algum, a árvore sintática anotada foi gravada em
`arvores_fonte1.txt`.

### 6.2 Saída de tela para o `fonte2.txt` (os três tipos de erro)

```
--------- RESUMO DA ANALISE ---------
Erros lexicos....: 3
Erro lexico [Caractere invalido] (L:30, C:16): '@'
Erro lexico [Identificador malformado] (L:31, C:9): '123contador'
Erro lexico [String nao fechada] (L:32, C:20): '"Oi ;'
Erros sintaticos.: 4
Erro sintatico (L:30): encontrado literal inteiro, esperado ';'
Erro sintatico (L:33): encontrado '='
Erro sintatico (L:36): encontrado ';'
Erro sintatico (L:40): encontrado '}', esperado ';'
Erros semanticos.: 11
Erro semantico [Funcao sem retorno] (L:9): funcao 'semRetorno' e do tipo 'float' mas nao possui comando return
Erro semantico [Redeclaracao de variavel] (L:19): 'valor' ja foi declarado na linha 14
Erro semantico [Variavel nao declarada] (L:20): identificador 'resultado' usado sem declaracao previa
Erro semantico [Variavel nao inicializada] (L:21): 'taxa' e lido antes de receber um valor
Erro semantico [Tipo incompativel em atribuicao] (L:22): nao e possivel atribuir valor do tipo 'string' a 'valor', do tipo 'int'
Erro semantico [Divisao por zero] (L:23): o divisor da expressao e a constante zero
Erro semantico [Numero de argumentos incompativel] (L:24): funcao 'dobro' espera 1 argumento(s), mas recebeu 2
Erro semantico [Tipo de argumento incompativel] (L:25): argumento 1 de 'dobro' espera tipo 'int', mas recebeu 'string'
Erro semantico [Funcao nao declarada] (L:26): funcao 'somar' nao foi declarada
Erro semantico [Comando break fora de laco] (L:27): 'break' so pode aparecer dentro de while, for ou do-while
Erro semantico [Funcao sem retorno] (L:13): funcao 'main' e do tipo 'int' mas nao possui comando return
Avisos...........: 2
Aviso semantico [Identificador declarado e nao utilizado] (L:9): 'semRetorno' foi declarado no escopo 'global' e nunca e usado
Aviso semantico [Identificador declarado e nao utilizado] (L:10): 'parcial' foi declarado no escopo 'semRetorno' e nunca e usado
-------------------------------------
```

Observe que **os três tipos de erro aparecem com o seu tipo e a sua linha**, e que a
análise chegou até a última linha do arquivo (o erro da linha 40 é o penúltimo comando)
graças à recuperação descrita na seção 3.5.

### 6.3 Os arquivos de teste

**`fonte1.txt` — correto nas três fases.** Exercita import de biblioteca, três funções
(duas com parâmetros), chamadas de função com verificação de assinatura, declarações com
inicialização, laço `while`, incremento, comando `write`, comentários de linha e de
bloco, expressão lógica combinando comparações e dois comandos `return` com o tipo
correto.

**`fonte2.txt` — contém os três tipos de erro, como exige a especificação:**

| Linha | Trecho | Erro |
|---|---|---|
| 30 | `valor = 10 @ 2;` | **léxico** — caractere inválido |
| 31 | `int 123contador = 5;` | **léxico** — identificador malformado |
| 32 | `string texto = "Oi ;` | **léxico** — string não fechada |
| 30, 33 | consequência dos dois primeiros erros léxicos | **sintático** — o token que faltou desarruma o comando |
| 36 | `valor = valor + ;` | **sintático** — falta o operando direito |
| 39/40 | `valor = valor + 1` | **sintático** — falta `;` |
| 9 | `float semRetorno(...) { ... }` | **semântico** — função `float` sem `return` |
| 19 | `int valor = 99;` | **semântico** — redeclaração de variável |
| 20 | `resultado = valor + 1;` | **semântico** — variável não declarada |
| 21 | `write(taxa);` | **semântico** — variável não inicializada |
| 22 | `valor = nome;` | **semântico** — `string` atribuída a `int` |
| 23 | `valor = valor / 0;` | **semântico** — divisão por zero |
| 24 | `valor = dobro(valor, 3);` | **semântico** — número de argumentos |
| 25 | `valor = dobro(nome);` | **semântico** — tipo do argumento |
| 26 | `somar(valor, 2);` | **semântico** — função não declarada |
| 27 | `break;` | **semântico** — `break` fora de laço |
| 42 | `return` sem valor em `int main` | **semântico** — função sem retorno |

---

## 7. Limitações conhecidas

Registradas por honestidade técnica e como sugestão de trabalhos futuros:

1. **Escopo por função, não por bloco.** Já existe uma pilha de escopos, mas com apenas
   dois níveis: global e função. Uma variável declarada dentro de um `if` ou de um
   `while` continua visível no resto da função, como em JavaScript com `var`. A evolução
   natural é abrir/fechar escopo também na regra `bloco`.
2. **Não há análise de fluxo de controle.** O compilador detecta que uma função não-`void`
   não possui *nenhum* `return`, mas não detecta que exista um caminho de execução capaz
   de chegar ao fim da função sem passar por um — isso exigiria construir o grafo de
   fluxo de controle.
3. **A divisão por zero só é detectada quando o divisor é constante.** `valor / x` com
   `x = 0` em tempo de execução não é (nem poderia ser) apontado em tempo de compilação.
4. **Funções devem ser declaradas antes de serem chamadas**, já que a análise semântica
   é de uma passagem só; não há a pré-varredura de assinaturas que linguagens com
   declaração postergada exigem.
5. **Coerção numérica silenciosa.** Atribuir um `float` a um `int` é aceito sem aviso de
   perda de precisão, seguindo a tradição do C.

---

## 8. Referências

AHO, A. V.; LAM, M. S.; SETHI, R.; ULLMAN, J. D. **Compiladores: princípios, técnicas e
ferramentas.** 2. ed. São Paulo: Pearson Addison Wesley, 2008. (Capítulos 2, 3, 4, 5 e
6 — em especial o capítulo 4, "Análise Sintática" (LR/LALR), e o capítulo 5, "Tradução
Dirigida por Sintaxe", base da gramática de atributos usada neste trabalho.)

KNUTH, D. E. Semantics of Context-Free Languages. **Mathematical Systems Theory**, v. 2,
n. 2, p. 127–145, 1968. (Artigo que introduziu o conceito de gramática de atributos e a
distinção entre atributos sintetizados e herdados.)

LOUDEN, K. C. **Compiladores: princípios e práticas.** São Paulo: Pioneira Thomson
Learning, 2004. (Capítulo 5 — análise sintática ascendente e uso do Yacc; capítulo 6 —
análise semântica e tabela de símbolos.)

DELAMARO, M. E. **Como construir um compilador utilizando ferramentas Java.** São Paulo:
Novatec, 2004.

COOPER, K. D.; TORCZON, L. **Engineering a Compiler.** 2. ed. Burlington: Morgan
Kaufmann, 2011. (Capítulo 4 — "Context-Sensitive Analysis", com exemplos de verificação
de tipos por gramáticas de atributos.)

GRUNE, D.; VAN REEUWIJK, K.; BAL, H. E.; JACOBS, C. J. H.; LANGENDOEN, K. **Modern
Compiler Design.** 2. ed. New York: Springer, 2012. (Capítulo 3 — avaliação de
atributos.)

LEVINE, J. **flex & bison: Text Processing Tools.** Sebastopol: O'Reilly Media, 2009.
(Referência principal para a escrita de `trab_1.y`: `%union`, `%type`, precedência de
operadores e recuperação de erros com o token `error`.)

DONNELLY, C.; STALLMAN, R. **Bison — The Yacc-compatible Parser Generator.** Free
Software Foundation. Disponível em: <https://www.gnu.org/software/bison/manual/>.
Acesso em: 1 dez. 2026.

PAXSON, V. et al. **Lexical Analysis with Flex — Manual do usuário.** Disponível em:
<https://westes.github.io/flex/manual/>. Acesso em: 1 dez. 2026.

MASCARENHAS, J. D. **Compiladores para humanos: análise léxica, sintática e
semântica.** Disponível em:
<https://johnidm.gitbooks.io/compiladores-para-humanos/content/>. Acesso em: 1 dez. 2026.

SPITERI STAINES, A. **Compiler Construction — CSA2201 Lecture Notes.** University of
Malta. Disponível em: <http://www.cs.um.edu.mt/~sspi3/CSA2201_Lecture-2012.pdf>.
Acesso em: 1 dez. 2026.

MISHRA, B. **Lex and Yacc Tutorial.** IIT Kharagpur. Disponível em:
<https://cse.iitkgp.ac.in/~bivasm/notes/LexAndYaccTutorial.pdf>. Acesso em: 1 dez. 2026.
