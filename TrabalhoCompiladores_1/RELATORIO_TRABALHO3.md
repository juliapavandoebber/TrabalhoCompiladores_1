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
| 1 | Análise léxica | Scanner em Flex com 15 classes de token e detecção de erros léxicos |
| 2 | Análise sintática | Parser descendente recursivo (30 regras), árvore de análise e recuperação de erros |
| 3 | Análise semântica | Gramática de atributos, tabela de símbolos com atributos e verificação de tipos |

Ao ser executado, o programa pede o nome do arquivo-fonte, processa as três fases e
grava um relatório completo em `saida_<fonte>.txt`, além de exibir na tela um resumo
com **o tipo de cada erro e a linha em que ele ocorreu**. Quando o código-fonte não
possui nenhum erro (léxico, sintático ou semântico), a árvore de análise sintática
anotada com os atributos semânticos é gravada em `arvores_<fonte>.txt`.

### 1.1 Arquitetura e fluxo de execução

```
arquivo-fonte
      │
      ▼
 ┌─────────────────┐
 │ ANÁLISE LÉXICA  │  yylex()  (trab_1.l)
 └─────────────────┘
      │  ├──► TokenNode*  (lista) ─────────────► Tabela 1 (tokens válidos)
      │  ├──► ErroLexNode* (lista) ────────────► Tabela 3 (erros léxicos)
      │  └──► vetor_tokens[] (array)
      │                 │
      ▼                 ▼
 ┌──────────────────────────────────────────┐
 │ ANÁLISE SINTÁTICA + SEMÂNTICA (1 passo)  │  parser_executar()  (parser.c)
 │  • regras gramaticais  r_*()             │
 │  • ações semânticas embutidas            │  (semantica.c, tabela_simbolos.c)
 └──────────────────────────────────────────┘
      │  ├──► NoAST* (árvore anotada com o atributo "tipo")
      │  ├──► Tabela de Símbolos ───────────► Tabela 2
      │  ├──► lista de erros sintáticos ────► seção ANÁLISE SINTÁTICA
      │  └──► lista de erros semânticos ────► seção ANÁLISE SEMÂNTICA
      ▼
 saida_<fonte>.txt   +   arvores_<fonte>.txt (apenas se não houver erros)
```

As análises sintática e semântica acontecem em **uma única passagem**: cada função de
regra gramatical executa, logo após reconhecer os símbolos da produção, a *ação
semântica* correspondente. Esse é o modelo clássico de tradução dirigida pela sintaxe
descrito por Aho et al. (2008, cap. 5) para gramáticas L-atribuídas, que podem ser
avaliadas em uma única varredura da esquerda para a direita — exatamente o que um
parser descendente recursivo faz.

### 1.2 Arquivos do projeto

| Arquivo | Conteúdo |
|---|---|
| `trab_1.l` | Especificação Flex (análise léxica) + `main()` que orquestra as fases |
| `token.h` | Enumeração das 15 classes de token e estruturas das listas/vetor de tokens |
| `parser.h` / `parser.c` | Analisador sintático descendente recursivo **e** ações semânticas |
| `semantica.h` / `semantica.c` | Regras de tipos da gramática de atributos e registro dos erros semânticos |
| `tabela_simbolos.h` / `.c` | Tabela de símbolos com os atributos de cada identificador |
| `arvore.h` / `arvore.c` | Árvore de análise sintática anotada com o atributo `tipo` |
| `fonte1.txt` | Programa-exemplo **correto** (sem nenhum erro) |
| `fonte2.txt` | Programa-exemplo **incorreto** (erros léxicos, sintáticos e semânticos) |

### 1.3 Como compilar e executar

```sh
flex trab_1.l
gcc lex.yy.c parser.c arvore.c tabela_simbolos.c semantica.c -o a.exe
./a.exe
```

O programa pergunta o nome do arquivo-fonte (`fonte1.txt` ou `fonte2.txt`).

---

## 2. Etapa Léxica

### 2.1 Classes de token

O analisador léxico reconhece **15 classes de token** (`token.h`), produzidas pelas
expressões regulares da seção de definições de `trab_1.l`:

| # | Classe | Expressão regular / lexemas |
|---|---|---|
| 1 | `TK_RESERVADA` | `while`, `for`, `if`, `else`, `do`, `int`, `void`, `float`, `double`, `long`, `than`, `bool`, `char`, `string`, `return`, `break`, `struct`, `type`, `static`, `const`, `def`, `import`, `try`, `catch`, `throw`, `read`, `write` |
| 2 | `TK_IDENTIFICADOR` | `{LETRA}({LETRA}\|{DIGITO}\|"_")*` |
| 3 | `TK_INTEIRO` | `("+"\|"-")?{DIGITO}+` |
| 4 | `TK_FLOAT` | `{INTEIRO}*"."{DIGITO}+` |
| 5 | `TK_STRING` | `\"[^\n\"]*\"` |
| 6 | `TK_CHAR` | `\'({LETRA}\|{DIGITO})\'` |
| 7 | `TK_OP_ARITMETICO` | `+` `-` `*` `/` `\` `:` `x` `.` `++` `--` |
| 8 | `TK_OP_RELACIONAL` | `==` `!=` `>` `<` `>=` `<=` |
| 9 | `TK_OP_LOGICO` | `&&` `\|\|` `!` |
| 10 | `TK_OP_ATRIBUICAO` | `=` `+=` `-=` `*=` `/=` |
| 11 | `TK_OP_BITWISE` | `&` `\|` `^` `~` `<<` `>>` |
| 12 | `TK_PARENTESES` | `(` `)` |
| 13 | `TK_CHAVES` | `{` `}` |
| 14 | `TK_COLCHETES` | `[` `]` |
| 15 | `TK_PONTUACAO` | `,` `.` `;` `:` |

Comentários de linha (`// ...`) e de bloco (`/* ... */`, implementado com o estado
exclusivo `%x COMENTARIO_BLOCO`) são descartados pelo scanner, contando corretamente
as quebras de linha internas, e por isso não chegam ao analisador sintático.

### 2.2 Erros léxicos tratados

| Erro | Padrão que o detecta |
|---|---|
| Caractere inválido | `.` (regra final, captura qualquer símbolo fora do alfabeto) |
| String não fechada | `\"[^\"\n]*\n` |
| Identificador malformado (começa com dígito) | `{DIGITO}+({LETRA}\|"_")+({LETRA}\|{DIGITO}\|"_")*` |
| Float sem casas decimais | `{DIGITO}+"."` |

Cada erro é registrado por `registrar_erro_lexico()` em uma lista encadeada própria
(`ErroLexNode`), **separada** da lista de tokens válidos, e impressa na Tabela 3 com
lexema, motivo, linha e coluna.

### 2.3 Alterações feitas na etapa léxica

**No Trabalho 2:**

- Criação da 15ª classe `TK_OP_BITWISE` (`&`, `|`, `^`, `~`, `<<`, `>>`).
- Novas palavras reservadas `read` e `write` para os comandos de entrada e saída.
- Suporte a comentários de bloco `/* ... */`.
- Separação dos erros léxicos em uma lista/tabela própria (antes eles eram misturados
  aos tokens válidos na mesma tabela).

**No Trabalho 3:**

- **Correção do operador de divisão**: o padrão `OPERADORARIT` não incluía `/`, de
  modo que toda divisão era classificada como "caractere inválido", embora a gramática
  do Trabalho 2 já previsse a regra `termo ::= fator { ("*"|"/") fator }`. O padrão
  passou a ser `("+"|"-"|"*"|"/"|"\\"|":"|"x"|"."|"++"|"--")`. A precedência de maior
  casamento do Flex garante que `//` (comentário), `/*` (comentário de bloco) e `/=`
  (atribuição composta) continuem vencendo o `/` isolado.
- **A tabela de símbolos deixou de ser preenchida pelo scanner.** Antes, a regra
  `{IDENTIFICADOR}` chamava `tabela_simbolos_inserir()` e o tipo era "adivinhado"
  olhando a palavra reservada imediatamente anterior. Esse heurístico não consegue
  distinguir uma **declaração** de um **uso** — distinção indispensável para detectar
  variável não declarada e redeclaração. Agora o scanner apenas reconhece o token, e
  quem insere/consulta a tabela são as ações semânticas das regras gramaticais
  (seção 4).

---

## 3. Etapa Sintática

### 3.1 Gramática (EBNF)

Notação: `[ ]` = opcional, `{ }` = zero ou mais repetições, `|` = alternativa.
São **30 regras**, cada uma implementada por uma função `r_*` em `parser.c`.

| # | Regra | EBNF | Função |
|---|-------|------|--------|
| 1 | `programa` | `{ declaracao_biblioteca } { declaracao_funcao }` | `r_programa` |
| 2 | `declaracao_biblioteca` | `"import" (identificador \| string) ";"` | `r_declaracao_biblioteca` |
| 3 | `declaracao_funcao` | `["def"] tipo identificador "(" [lista_parametros] ")" bloco` | `r_declaracao_funcao` |
| 4 | `lista_parametros` | `parametro { "," parametro }` | `r_lista_parametros` |
| 5 | `parametro` | `tipo identificador` | `r_parametro` |
| 6 | `bloco` | `"{" { comando } "}"` | `r_bloco` |
| 7 | `comando` | `bloco \| condicional \| repeticao \| comando_leitura \| comando_escrita \| comando_retorno \| declaracao_variavel \| chamada_funcao ";" \| comando_incremento \| atribuicao` | `r_comando` |
| 8 | `declaracao_variavel` | `tipo identificador ["=" expressao] ";"` | `r_declaracao_variavel` |
| 9 | `tipo` | `"int" \| "float" \| "double" \| "long" \| "bool" \| "char" \| "string" \| "void"` | `r_tipo` |
| 10 | `atribuicao` | `identificador op_atribuicao expressao ";"` | `r_atribuicao` |
| 11 | `op_atribuicao` | `"=" \| "+=" \| "-=" \| "*=" \| "/="` | (inline em `r_atribuicao`) |
| 12 | `comando_incremento` | `identificador ("++" \| "--") ";"` | `r_comando_incremento` |
| 13 | `condicional` | `"if" "(" expressao ")" bloco ["else" bloco]` | `r_condicional` |
| 14 | `repeticao` | `laco_while \| laco_for \| laco_do_while` | `r_repeticao` |
| 15 | `laco_while` | `"while" "(" expressao ")" bloco` | `r_laco_while` |
| 16 | `laco_for` | `"for" "(" (declaracao_variavel \| atribuicao) expressao ";" (incremento \| atribuicao) ")" bloco` | `r_laco_for` |
| 17 | `laco_do_while` | `"do" bloco "while" "(" expressao ")" ";"` | `r_laco_do_while` |
| 18 | `comando_leitura` | `"read" "(" identificador ")" ";"` | `r_comando_leitura` |
| 19 | `comando_escrita` | `"write" "(" expressao ")" ";"` | `r_comando_escrita` |
| 20 | `comando_retorno` | `"return" [expressao] ";"` | `r_comando_retorno` |
| 21 | `chamada_funcao` | `identificador "(" [lista_argumentos] ")"` | `r_chamada_funcao` |
| 22 | `lista_argumentos` | `expressao { "," expressao }` | (inline em `r_chamada_funcao`) |
| 23 | `expressao` | `expressao_logica` | `r_expressao` |
| 24 | `expressao_logica` | `expressao_bitwise { ("&&" \| "\|\|") expressao_bitwise }` | `r_expressao_logica` |
| 25 | `expressao_bitwise` | `expressao_relacional { ("&" \| "\|" \| "^" \| "<<" \| ">>") expressao_relacional }` | `r_expressao_bitwise` |
| 26 | `expressao_relacional` | `expressao_aritmetica [ ("==" \| "!=" \| ">" \| "<" \| ">=" \| "<=") expressao_aritmetica ]` | `r_expressao_relacional` |
| 27 | `expressao_aritmetica` | `termo { ("+" \| "-") termo }` | `r_expressao_aritmetica` |
| 28 | `termo` | `fator { ("*" \| "/") fator }` | `r_termo` |
| 29 | `fator` | `identificador \| chamada_funcao \| numero \| string \| char \| "(" expressao ")" \| ("!" \| "-" \| "~") fator` | `r_fator` |
| 30 | `numero` | `inteiro \| float` | (inline em `r_fator`) |

As regras 23–29 formam a cascata de precedência
`lógico → bitwise → relacional → aritmético → termo → fator`, o que permite escrever
expressões como `(a + b) * 2 > 10 && (x & 1)` com a associatividade esperada.

### 3.2 Funcionamento do analisador sintático

O parser é **descendente recursivo LL(1)** escrito à mão (sem Bison/Yacc), com um
único ponto de *lookahead* extra para desambiguar, quando o token atual é um
identificador, entre *atribuição*, *chamada de função* e *incremento*
(`r_comando`, linhas 332–376 de `parser.c`). Ele consome o vetor `vetor_tokens`
produzido pelo scanner, isto é, **não depende do Flex**: trocar o analisador léxico
não exigiria alterar uma linha do parser.

### 3.3 Recuperação de erros sintáticos

Erros são reportados no formato
`Erro sintatico (L:<linha>, C:<coluna>): esperado <X>, encontrado '<Y>'` e tratados em
**modo pânico** pela função `sincronizar()`: o parser avança até encontrar um `;`
(que é consumido, encerrando o comando) ou um `}`/fim de arquivo (que **não** é
consumido, para que o bloco em aberto possa ser fechado). Assim, a análise continua e
vários erros são relatados em uma única execução, em vez de parar no primeiro.

### 3.4 Árvore de análise sintática

A árvore gerada é uma **árvore de análise concreta**: cada regra aplicada vira um nó
interno rotulado com o nome da regra e cada terminal consumido vira uma folha com o
próprio lexema. **Novidade do Trabalho 3:** os nós cujo atributo semântico `tipo` foi
calculado saem anotados com ele, o que torna a árvore uma evidência direta da
gramática de atributos em funcionamento:

```
├── LACO_WHILE
│   ├── while
│   ├── (
│   ├── EXPRESSAO_RELACIONAL  {tipo: bool}
│   │   ├── contador  {tipo: int}
│   │   ├── <=
│   │   └── 10  {tipo: int}
│   ├── )
│   └── BLOCO
│       ├── {
│       ├── ATRIBUICAO  {tipo: int}
│       │   ├── total
│       │   ├── =
│       │   ├── CHAMADA_FUNCAO  {tipo: int}
│       │   │   ├── soma
│       │   │   ├── (
│       │   │   ├── LISTA_ARGUMENTOS
│       │   │   │   ├── total  {tipo: int}
│       │   │   │   ├── ,
│       │   │   │   └── contador  {tipo: int}
│       │   │   └── )
│       │   └── ;
│       ├── COMANDO_INCREMENTO  {tipo: int}
│       │   ├── contador
│       │   ├── ++
│       │   └── ;
│       └── }
```

---

## 4. Etapa Semântica (Trabalho 3)

### 4.1 Estratégia de implementação

A análise semântica foi implementada como uma **tradução dirigida pela sintaxe**: as
ações semânticas estão embutidas nas funções das regras gramaticais de `parser.c` e
são executadas durante o mesmo percurso da análise sintática. Os cálculos de tipo e o
registro dos erros ficam isolados em `semantica.c`, e o armazenamento dos atributos de
cada identificador fica em `tabela_simbolos.c`. Essa separação mantém cada módulo com
uma responsabilidade só:

| Módulo | Responsabilidade |
|---|---|
| `parser.c` | *Quando* cada atributo é calculado e *qual* regra semântica se aplica |
| `semantica.c` | *Como* os tipos se combinam e se são compatíveis; registro dos erros |
| `tabela_simbolos.c` | *Onde* os atributos dos identificadores ficam guardados |
| `arvore.c` | Transporte do atributo sintetizado `tipo` entre as regras (campo do nó) |

### 4.2 Atributos definidos

A gramática de atributos usa **dois tipos de atributos** (requisito mínimo do
trabalho), somados aos atributos de identificador guardados na tabela de símbolos:

#### (a) Atributo **sintetizado**: `tipo`

Calculado de baixo para cima, dos nós folha em direção à raiz. Está materializado no
campo `tipo` do nó da árvore (`arvore.h`):

```c
typedef struct NoAST {
    char rotulo[160];
    char tipo[20];      /* atributo sintetizado "tipo" calculado pela analise semantica */
    struct NoAST *filhos[MAX_FILHOS];
    int n_filhos;
} NoAST;
```

Ele nasce nas folhas (regra `fator`): um literal recebe o tipo da sua classe léxica e
um identificador recebe o tipo gravado na tabela de símbolos. Depois sobe pela cascata
de expressões, combinando-se a cada operador binário.

#### (b) Atributo **herdado**: `tipo_esperado`

Calculado de cima para baixo: o contexto (a declaração, a variável de destino, o
parâmetro formal ou o tipo de retorno da função) impõe o tipo que a subexpressão
precisa produzir. Ele é materializado de duas formas no código:

- como **parâmetro** `tipo_esperado` da função auxiliar `verificar_atribuicao()`
  (`parser.c`, linhas 114–121), usada por `declaracao_variavel`, `atribuicao` e pelo
  passo de incremento do `for`;
- como a variável de contexto `funcao_atual_tipo` (`parser.c`, linhas 20–21), definida
  ao entrar em `declaracao_funcao` e consumida lá dentro por `comando_retorno` e por
  `parametro` — é literalmente um atributo que o símbolo-pai passa aos filhos:

```c
/* Contexto da funcao sendo analisada: materializa o atributo herdado
 * "tipo_retorno_esperado" consumido pela regra comando_retorno. */
static char funcao_atual_nome[MAX_LEXEMA] = "";
static char funcao_atual_tipo[20] = "";
```

#### (c) Atributos de identificador (tabela de símbolos)

| Atributo | Significado | Calculado em |
|---|---|---|
| `tipo` | tipo da variável ou tipo de retorno da função | `declaracao_variavel`, `parametro`, `declaracao_funcao` |
| `categoria` | `variavel` ou `funcao` | `declaracao_variavel`/`parametro` vs. `declaracao_funcao` |
| `linha_decl` | linha da declaração (usada nas mensagens de redeclaração) | regras de declaração |
| `ocorrencias` | quantas vezes o identificador aparece | cada uso, em `usar_identificador()` |
| `n_parametros` / `tipos_parametros[]` | assinatura da função | `parametro` |

### 4.3 Regras da gramática de atributos e os trechos de código correspondentes

Notação: `↑` = atributo sintetizado, `↓` = atributo herdado.

---

**R1. `tipo → "int" | "float" | ... | "void"`**

> `tipo.tipo ↑ := lexema`

```c
static NoAST* r_tipo(void) {                                    /* parser.c:421 */
    if (tipo_eh(TK_RESERVADA) && eh_palavra_tipo(atual()->lexema)) {
        no = no_criar(atual()->lexema);
        no_set_tipo(no, atual()->lexema);
        avancar();
        return no;
    }
```

---

**R2. `fator → identificador`**

> se `identificador` ∉ tabela ⇒ **erro: variável não declarada**
> senão `fator.tipo ↑ := tabela[identificador].tipo` e `ocorrencias += 1`

```c
static const char* usar_identificador(const char *nome, int linha) {   /* parser.c:99 */
    Simbolo *s = tabela_simbolos_buscar(nome);
    if (!s) {
        semantica_erro(linha, "Variavel nao declarada",
                       "identificador '%s' usado sem declaracao previa", nome);
        return "indefinido";
    }
    tabela_simbolos_registrar_uso(nome);
    return s->tipo;
}
```

```c
/* em r_fator (parser.c:901) */
no = no_criar(atual()->lexema);
avancar();
no_set_tipo(no, usar_identificador(nome_var, linha_uso));
```

---

**R3. `fator → inteiro | float | string | char`**

> `fator.tipo ↑ := int | float | string | char`, conforme a classe léxica do literal

```c
if (tipo_eh(TK_INTEIRO) || tipo_eh(TK_FLOAT) || tipo_eh(TK_STRING) || tipo_eh(TK_CHAR)) {
    TipoToken classe = atual()->tipo;
    no = no_criar(atual()->lexema);
    avancar();
    if (classe == TK_INTEIRO)      no_set_tipo(no, "int");
    else if (classe == TK_FLOAT)   no_set_tipo(no, "float");
    else if (classe == TK_STRING)  no_set_tipo(no, "string");
    else                           no_set_tipo(no, "char");
    return no;
}
```

---

**R4. `expressao_aritmetica → termo op termo` e `termo → fator op fator`**

> `resultado.tipo ↑ := tipoOperacao(aritmética, esq.tipo ↑, op, dir.tipo ↑)`
> ⇒ **erro de tipo** se algum operando não for numérico

```c
static NoAST* r_termo(void) {                                   /* parser.c:872 */
    NoAST *esq = r_fator();
    while (lexema_eh("*") || lexema_eh("/")) {
        ...
        dir = r_fator();
        no_add_filho(no, dir);
        no_set_tipo(no, semantica_tipo_operacao("aritmetica", esq->tipo, operador, dir->tipo, linha_op));
        esq = no;
    }
    return esq;
}
```

As regras `expressao_relacional`, `expressao_logica` e `expressao_bitwise`
(`parser.c`, linhas 768–845) seguem exatamente o mesmo padrão, mudando apenas a
categoria passada para `semantica_tipo_operacao()`.

---

**R5. `declaracao_variavel → tipo identificador "=" expressao ";"`**

> se `identificador` ∈ tabela ⇒ **erro: redeclaração**
> senão insere na tabela com `tipo ↑` e `categoria := variavel`
> `expressao.tipo_esperado ↓ := tipo.tipo ↑`
> se ¬compatível(`tipo_esperado ↓`, `expressao.tipo ↑`) ⇒ **erro de atribuição**

```c
static NoAST* r_declaracao_variavel(void) {                     /* parser.c:378 */
    ...
    if (nome_var[0]) {
        if (!tabela_simbolos_declarar_variavel(nome_var, tipo_no->rotulo, linha_var)) {
            Simbolo *existente = tabela_simbolos_buscar(nome_var);
            semantica_erro(linha_var, "Redeclaracao de variavel",
                           "'%s' ja foi declarado na linha %d",
                           nome_var, existente ? existente->linha_decl : 0);
        }
    }

    if (lexema_eh("=")) {
        no_add_filho(no, consumir("="));
        expr = r_expressao();
        no_add_filho(no, expr);
        if (nome_var[0]) {
            verificar_atribuicao(tipo_no->rotulo, expr->tipo, nome_var, linha_var);
        }
    }
```

---

**R6. `atribuicao → identificador op_atribuicao expressao ";"`**

> `tipo_destino ↓ := tabela[identificador].tipo` (e verifica se foi declarado)
> se ¬compatível(`tipo_destino ↓`, `expressao.tipo ↑`) ⇒ **erro de atribuição**

```c
static NoAST* r_atribuicao(void) {                              /* parser.c:438 */
    ...
    strncpy(tipo_destino, usar_identificador(nome_var, linha_var), sizeof(tipo_destino) - 1);
    ...
    expr = r_expressao();
    no_add_filho(no, expr);
    if (nome_var[0]) {
        verificar_atribuicao(tipo_destino, expr->tipo, nome_var, linha_var);
    }
```

```c
static void verificar_atribuicao(const char *tipo_esperado, const char *tipo_obtido,
                                 const char *destino, int linha) {     /* parser.c:114 */
    if (!semantica_tipos_compativeis(tipo_esperado, tipo_obtido)) {
        semantica_erro(linha, "Tipo incompativel em atribuicao",
                       "nao e possivel atribuir valor do tipo '%s' a '%s', do tipo '%s'",
                       tipo_obtido, destino, tipo_esperado);
    }
}
```

---

**R7. `declaracao_funcao → tipo identificador "(" parametros ")" bloco`**

> se `identificador` ∈ tabela ⇒ **erro: redeclaração de função**
> senão insere com `categoria := funcao` e `tipo := tipo.tipo ↑` (tipo de retorno)
> `bloco.tipo_retorno_esperado ↓ := tipo.tipo ↑`

```c
static NoAST* r_declaracao_funcao(void) {                       /* parser.c:217 */
    ...
    if (nome_func[0]) {
        if (!tabela_simbolos_declarar_funcao(nome_func, tipo_no->rotulo, linha_func)) {
            Simbolo *existente = tabela_simbolos_buscar(nome_func);
            semantica_erro(linha_func, "Redeclaracao de funcao",
                           "'%s' ja foi declarado na linha %d",
                           nome_func, existente ? existente->linha_decl : 0);
        }
    }

    /* atributo herdado: tipo de retorno esperado dentro do corpo desta funcao */
    strncpy(funcao_atual_nome, nome_func, sizeof(funcao_atual_nome) - 1);
    strncpy(funcao_atual_tipo, tipo_no->rotulo, sizeof(funcao_atual_tipo) - 1);
```

---

**R8. `parametro → tipo identificador`**

> declara o parâmetro como variável **e** acrescenta `tipo.tipo ↑` à assinatura da
> função corrente (atributo herdado `funcao_atual_nome ↓`)

```c
static NoAST* r_parametro(void) {                               /* parser.c:281 */
    ...
    if (!tabela_simbolos_declarar_variavel(nome_param, tipo_no->rotulo, linha_param)) { ... }
    if (funcao_atual_nome[0]) {
        tabela_simbolos_add_parametro(funcao_atual_nome, tipo_no->rotulo);
    }
```

---

**R9. `chamada_funcao → identificador "(" lista_argumentos ")"`**

> se `identificador` ∉ tabela ⇒ **erro: função não declarada**
> se `categoria ≠ funcao` ⇒ **erro: identificador não é função**
> se `n_argumentos ≠ n_parametros` ⇒ **erro: número de argumentos incompatível**
> para cada *i*: se ¬compatível(`parametro_i.tipo ↓`, `argumento_i.tipo ↑`) ⇒ **erro de argumento**
> `chamada_funcao.tipo ↑ := tabela[identificador].tipo` (tipo de retorno)

```c
static NoAST* r_chamada_funcao(void) {                          /* parser.c:695 */
    f = tabela_simbolos_buscar(nome_func);
    if (!f) {
        semantica_erro(linha_chamada, "Funcao nao declarada",
                       "funcao '%s' nao foi declarada", nome_func);
        no_set_tipo(no, "indefinido");
    } else if (f->categoria != CAT_FUNCAO) {
        semantica_erro(linha_chamada, "Identificador nao e funcao", ...);
        no_set_tipo(no, "indefinido");
    } else {
        tabela_simbolos_registrar_uso(nome_func);
        if (f->n_parametros != n_args) {
            semantica_erro(linha_chamada, "Numero de argumentos incompativel",
                           "funcao '%s' espera %d argumento(s), mas recebeu %d",
                           nome_func, f->n_parametros, n_args);
        } else {
            for (i = 0; i < n_args; i++) {
                if (!semantica_tipos_compativeis(f->tipos_parametros[i], argumentos[i]->tipo)) {
                    semantica_erro(linha_chamada, "Tipo de argumento incompativel",
                                   "argumento %d de '%s' espera tipo '%s', mas recebeu '%s'",
                                   i + 1, nome_func, f->tipos_parametros[i], argumentos[i]->tipo);
                }
            }
        }
        no_set_tipo(no, f->tipo);
    }
```

---

**R10. `comando_retorno → "return" [expressao] ";"`**

> `expressao.tipo_esperado ↓ := funcao_atual_tipo ↓`
> se a função é `void` e há expressão ⇒ **erro**
> se ¬compatível ⇒ **erro: tipo de retorno incompatível**
> se a função não é `void` e não há expressão ⇒ **erro**

```c
static NoAST* r_comando_retorno(void) {                         /* parser.c:654 */
    if (!lexema_eh(";")) {
        NoAST *expr = r_expressao();
        ...
        if (funcao_atual_nome[0]) {
            if (strcmp(funcao_atual_tipo, "void") == 0) {
                semantica_erro(linha_ret, "Tipo de retorno incompativel",
                               "funcao '%s' e do tipo void e nao pode retornar um valor",
                               funcao_atual_nome);
            } else if (!semantica_tipos_compativeis(funcao_atual_tipo, expr->tipo)) {
                semantica_erro(linha_ret, "Tipo de retorno incompativel",
                               "funcao '%s' deve retornar '%s', mas a expressao e do tipo '%s'",
                               funcao_atual_nome, funcao_atual_tipo, expr->tipo);
            }
        }
    } else { ... }
```

---

**R11. `comando_incremento → identificador ("++" | "--") ";"`** e
**`comando_leitura → "read" "(" identificador ")" ";"`**

> o identificador precisa estar declarado; no incremento, o tipo precisa ser numérico
> (a regra reaproveita a tabela aritmética, pois `x++` equivale a `x + 1`)

```c
tipo_var = usar_identificador(nome_var, linha_var);              /* parser.c:475 */
/* reaproveita a regra aritmetica: "x++" equivale a "x + 1" */
no_set_tipo(no, semantica_tipo_operacao("aritmetica", tipo_var, operador, "int", linha_var));
```

### 4.4 Regras de compatibilidade de tipos

Implementadas em `semantica.c`. Os tipos são agrupados em: **numéricos**
(`int`, `long`, `float`, `double`), **inteiros** (`int`, `long`), **reais**
(`float`, `double`) e os demais (`bool`, `char`, `string`, `void`).

```c
int semantica_tipos_compativeis(const char *esperado, const char *obtido) {
    if (eh_indefinido(esperado) || eh_indefinido(obtido)) return 1;
    if (strcmp(esperado, obtido) == 0) return 1;
    /* coercao implicita permitida apenas dentro do grupo numerico */
    if (eh_numerico(esperado) && eh_numerico(obtido)) return 1;
    return 0;
}
```

| Operação | Operandos aceitos | Tipo sintetizado |
|---|---|---|
| Aritmética (`+ - * /`, `++`, `--`) | ambos numéricos | `float` se algum for real, senão `int` |
| Relacional (`== != > < >= <=`) | ambos numéricos **ou** tipos idênticos | `bool` |
| Lógica (`&&`, `\|\|`) | numéricos ou `bool` | `bool` |
| Bit a bit (`& \| ^ << >>`) | ambos inteiros | `int` |
| Atribuição | tipos iguais ou coerção numérica | tipo do destino |

**Contenção de erros em cascata:** quando um operando já tem tipo `indefinido`
(resultado de um erro anterior, como o uso de uma variável não declarada), a regra é
suspensa e o resultado continua `indefinido`, sem gerar um segundo erro. Isso evita
que um único problema real produza dezenas de mensagens derivadas — prática
recomendada por Louden (2004, cap. 6) para relatórios de erro legíveis.

### 4.5 Erros semânticos detectados

Os onze casos cobertos foram escolhidos entre os erros semânticos mais frequentes em
linguagens populares (`ReferenceError` do JavaScript, `NameError` do Python,
*incompatible types* e *cannot find symbol* do Java, *too few arguments* do C):

| # | Tipo de erro | Exemplo que o dispara |
|---|---|---|
| 1 | Variável não declarada | `resultado = 10;` sem declarar `resultado` |
| 2 | Redeclaração de variável | `int valor = 10; int valor = 99;` |
| 3 | Redeclaração de função | duas funções com o mesmo nome |
| 4 | Função não declarada | `soma(valor, 10);` sem declarar `soma` |
| 5 | Identificador não é função | `a(2);` quando `a` é uma variável |
| 6 | Número de argumentos incompatível | `dobro(1, 2)` quando `dobro` tem 1 parâmetro |
| 7 | Tipo de argumento incompatível | `dobro(s)` com `s` do tipo `string` |
| 8 | Tipo incompatível em atribuição | `int a; a = "texto";` |
| 9 | Tipo incompatível em operação aritmética | `valor + texto` (`int` + `string`) |
| 10 | Tipo incompatível em comparação / lógica / bit a bit | `s > a`, `s && a`, `a & f` |
| 11 | Tipo de retorno incompatível | `return "texto";` em função `int`; `return 5;` em função `void` |

Formato da mensagem (com **tipo do erro** e **linha**, como pede a especificação):

```
Erro semantico [Tipo incompativel em atribuicao] (L:18): nao e possivel atribuir
valor do tipo 'string' a 'a', do tipo 'int'
```

---

## 5. Tabela de Símbolos

### 5.1 Estrutura

A tabela foi estendida no Trabalho 3 para comportar os atributos da gramática de
atributos (`tabela_simbolos.h`):

```c
typedef enum { CAT_VARIAVEL, CAT_FUNCAO } CategoriaSimbolo;

typedef struct {
    char nome[100];
    char tipo[20];                  /* tipo da variavel ou tipo de retorno da funcao */
    CategoriaSimbolo categoria;     /* variavel ou funcao */
    int linha_decl;                 /* linha em que o identificador foi declarado */
    int ocorrencias;                /* quantas vezes o identificador aparece no fonte */
    int n_parametros;                           /* apenas para funcoes */
    char tipos_parametros[MAX_PARAMETROS][20];  /* apenas para funcoes */
} Simbolo;
```

| Operação | Função | Usada por |
|---|---|---|
| Declarar variável/parâmetro | `tabela_simbolos_declarar_variavel` | R5, R8 |
| Declarar função | `tabela_simbolos_declarar_funcao` | R7 |
| Registrar parâmetro na assinatura | `tabela_simbolos_add_parametro` | R8 |
| Consultar (declarado? qual tipo?) | `tabela_simbolos_buscar` | R2, R6, R9, R10, R11 |
| Contabilizar uso | `tabela_simbolos_registrar_uso` | R2, R9, R11 |

As funções de declaração **retornam 0 quando o nome já existe**, e é esse retorno que
o parser converte no erro de redeclaração — a detecção de redeclaração é, portanto,
um efeito direto da própria inserção na tabela.

### 5.2 Tabela final do `fonte1.txt` (programa correto)

```
=================== TABELA 2: TABELA DE SIMBOLOS ===================
Nome               | Categoria  | Tipo       | Linha    | Ocorrencias | Parametros
-------------------+------------+------------+----------+-------------+-----------------------
soma               | funcao     | int        | 4        | 2           | int, int
a                  | variavel   | int        | 4        | 2           | -
b                  | variavel   | int        | 4        | 2           | -
media              | funcao     | float      | 8        | 2           | float, float
nota1              | variavel   | float      | 8        | 2           | -
nota2              | variavel   | float      | 8        | 2           | -
resultado          | variavel   | float      | 9        | 2           | -
main               | funcao     | int        | 13       | 1           | (sem parametros)
contador           | variavel   | int        | 14       | 4           | -
total              | variavel   | int        | 15       | 4           | -
valor              | variavel   | float      | 16       | 3           | -
media_final        | variavel   | float      | 17       | 3           | -
```

Leitura da tabela: `soma` é uma **função** que retorna `int` e cuja assinatura é
`(int, int)` — foi essa assinatura, registrada pela regra R8, que permitiu validar a
chamada `soma(total, contador)` na linha 21. `media_final` é uma **variável** `float`
declarada na linha 17 e usada 3 vezes.

### 5.3 Tabela final do `fonte2.txt` (programa com erros)

```
=================== TABELA 2: TABELA DE SIMBOLOS ===================
Nome               | Categoria  | Tipo       | Linha    | Ocorrencias | Parametros
-------------------+------------+------------+----------+-------------+-----------------------
main               | funcao     | int        | 1        | 1           | (sem parametros)
valor              | variavel   | int        | 2        | 9           | -
texto              | variavel   | string     | 6        | 2           | -
```

Note que `resultado` e `soma` **não** aparecem: eles foram usados sem jamais terem
sido declarados, e é justamente por não estarem na tabela que os erros semânticos 1 e
4 foram emitidos. O segundo `int valor` (linha 10) também não gerou uma nova linha —
gerou o erro de redeclaração.

---

## 6. Tratamento de erros e demonstração

### 6.1 Saída de tela para o `fonte1.txt` (programa correto)

```
Processando analise lexica...
Processando analise sintatica e semantica...

--------- RESUMO DA ANALISE ---------
Erros lexicos....: 0
Erros sintaticos.: 0
Erros semanticos.: 0
-------------------------------------
CONCLUIDO!
Verifique o arquivo: saida_fonte1.txt
```

Como não houve erro algum, a árvore de análise anotada foi gravada em
`arvores_fonte1.txt`.

### 6.2 Saída de tela para o `fonte2.txt` (os três tipos de erro)

```
--------- RESUMO DA ANALISE ---------
Erros lexicos....: 3
Erro lexico [Caractere invalido] (L:4, C:5): '@'
Erro lexico [String nao fechada] (L:6, C:20): '"Oi ;'
Erro lexico [Identificador malformado] (L:8, C:9): '123variavel'
Erros sintaticos.: 9
Erro sintatico (L:8, C:5): esperado um valor (identificador, numero, string, char ou '('), encontrado 'int'
Erro sintatico (L:8, C:21): esperado ';', encontrado '='
Erro sintatico (L:8, C:21): esperado um comando (declaracao, atribuicao, if, while, for, do, read, write ou return), encontrado '='
Erro sintatico (L:16, C:19): esperado ')', encontrado '{'
Erro sintatico (L:20, C:11): esperado '(', encontrado 'valor'
Erro sintatico (L:22, C:5): esperado ';', encontrado '}'
Erro sintatico (L:25, C:1): esperado um valor (identificador, numero, string, char ou '('), encontrado '}'
Erro sintatico (L:25, C:1): esperado ';', encontrado 'fim do arquivo'
Erro sintatico (L:25, C:1): esperado '}', encontrado 'fim do arquivo'
Erros semanticos.: 4
Erro semantico [Redeclaracao de variavel] (L:10): 'valor' ja foi declarado na linha 2
Erro semantico [Variavel nao declarada] (L:12): identificador 'resultado' usado sem declaracao previa
Erro semantico [Tipo incompativel em operacao aritmetica] (L:12): operador '+' nao se aplica aos tipos 'int' e 'string'
Erro semantico [Funcao nao declarada] (L:14): funcao 'soma' nao foi declarada
-------------------------------------
```

### 6.3 Os arquivos de teste

**`fonte1.txt` — correto nas três fases.** Exercita import de biblioteca, três
funções (duas com parâmetros), chamadas de função com verificação de assinatura,
declarações com inicialização, laço `while`, incremento, comando `write`, comentários
de linha e de bloco, expressão lógica combinando comparações e dois comandos `return`
com o tipo correto.

**`fonte2.txt` — contém os três tipos de erro, como exige a especificação:**

| Linha | Trecho | Erro |
|---|---|---|
| 4 | `@valor = 20;` | **léxico** — caractere inválido |
| 6 | `string texto = "Oi ;` | **léxico** — string não fechada |
| 8 | `int 123variavel = 5;` | **léxico** — identificador malformado |
| 16 | `if (valor > 5 {` | **sintático** — falta `)` |
| 20 | `while valor < 100) {` | **sintático** — falta `(` |
| 21 | `valor = valor + 1` | **sintático** — falta `;` |
| 24 | `return` | **sintático** — falta `;` |
| 10 | `int valor = 99;` | **semântico** — redeclaração de variável |
| 12 | `resultado = valor + texto;` | **semântico** — variável não declarada **e** `int + string` |
| 14 | `soma(valor, 10);` | **semântico** — função não declarada |

---

## 7. Limitações conhecidas

Registradas aqui por honestidade técnica e como sugestão de trabalhos futuros:

1. **Escopo único (global).** A tabela de símbolos é plana: não há pilha de escopos
   por bloco ou por função. Duas variáveis homônimas em funções diferentes são
   tratadas como redeclaração. A evolução natural seria uma tabela encadeada por
   escopo, com `abrir_escopo()`/`fechar_escopo()` nas regras `bloco` e
   `declaracao_funcao`, como descrito em Aho et al. (2008, seção 2.7).
2. **Não há verificação de caminho de retorno.** O compilador detecta um `return` com
   tipo errado, mas não detecta que uma função `int` possa terminar sem executar
   nenhum `return`, pois isso exige análise de fluxo de controle.
3. **A condição de `if`/`while` não é exigida como booleana**, seguindo a tradição do
   C, em que qualquer valor numérico serve como condição.
4. **Funções devem ser declaradas antes de serem chamadas**, já que a análise é de
   uma passagem só; não há a fase de pré-varredura de assinaturas que linguagens com
   declaração postergada exigem.

---

## 8. Referências

AHO, A. V.; LAM, M. S.; SETHI, R.; ULLMAN, J. D. **Compiladores: princípios, técnicas
e ferramentas.** 2. ed. São Paulo: Pearson Addison Wesley, 2008. (Capítulos 2, 3, 4,
5 e 6 — em especial o capítulo 5, "Tradução Dirigida por Sintaxe", base da gramática
de atributos usada neste trabalho.)

KNUTH, D. E. Semantics of Context-Free Languages. **Mathematical Systems Theory**,
v. 2, n. 2, p. 127–145, 1968. (Artigo que introduziu o conceito de gramática de
atributos e a distinção entre atributos sintetizados e herdados.)

LOUDEN, K. C. **Compiladores: princípios e práticas.** São Paulo: Pioneira Thomson
Learning, 2004. (Capítulo 4 — análise descendente recursiva e recuperação de erros em
modo pânico; capítulo 6 — análise semântica e tabela de símbolos.)

DELAMARO, M. E. **Como construir um compilador utilizando ferramentas Java.** São
Paulo: Novatec, 2004.

COOPER, K. D.; TORCZON, L. **Engineering a Compiler.** 2. ed. Burlington: Morgan
Kaufmann, 2011. (Capítulo 4 — "Context-Sensitive Analysis", com exemplos de
verificação de tipos por gramáticas de atributos.)

GRUNE, D.; VAN REEUWIJK, K.; BAL, H. E.; JACOBS, C. J. H.; LANGENDOEN, K. **Modern
Compiler Design.** 2. ed. New York: Springer, 2012. (Capítulo 3 — avaliação de
atributos.)

LEVINE, J. **flex & bison: Text Processing Tools.** Sebastopol: O'Reilly Media, 2009.

PAXSON, V. et al. **Lexical Analysis with Flex — Manual do usuário.** Disponível em:
<https://westes.github.io/flex/manual/>. Acesso em: 30 nov. 2026.

MASCARENHAS, J. D. **Compiladores para humanos: análise léxica, sintática e
semântica.** Disponível em:
<https://johnidm.gitbooks.io/compiladores-para-humanos/content/>.
Acesso em: 30 nov. 2026.

SPITERI STAINES, A. **Compiler Construction — CSA2201 Lecture Notes.** University of
Malta. Disponível em: <http://www.cs.um.edu.mt/~sspi3/CSA2201_Lecture-2012.pdf>.
Acesso em: 30 nov. 2026.

MISHRA, B. **Lex and Yacc Tutorial.** IIT Kharagpur. Disponível em:
<https://cse.iitkgp.ac.in/~bivasm/notes/LexAndYaccTutorial.pdf>.
Acesso em: 30 nov. 2026.
