# Trabalho 2 — Análise Léxica e Sintática (linguagem Pakao)

> **Nota:** este documento descreve o software **como ele foi entregue no Trabalho 2**,
> quando o analisador sintático era um parser descendente recursivo escrito à mão
> (`parser.c`). No Trabalho 3 esse parser foi substituído por um analisador gerado
> com o **yacc (bison)** a partir de `trab_1.y`. Todas as alterações estão descritas
> em `RELATORIO_TRABALHO3.md`, que é o relatório vigente do projeto.

## 1. Visão geral

O Trabalho 1 entregou apenas a fase léxica: um scanner Flex que reconhecia tokens e
os listava em uma única tabela, com erros léxicos misturados aos tokens válidos.

O Trabalho 2 evolui esse software em duas frentes:

1. **Léxico**: adição de uma 15ª classe de token e separação da saída em três
   tabelas distintas (tokens válidos, tabela de símbolos e erros léxicos).
2. **Sintático**: um Analisador Descendente Recursivo (escrito à mão em C, sem
   Bison/Yacc) que consome os tokens produzidos pelo léxico, valida a estrutura do
   programa segundo uma gramática com 30 regras, reporta erros sintáticos com
   recuperação em modo pânico e constrói uma árvore de análise sintática.

## 2. O que foi feito em cada etapa

### 2.1 Expansão do analisador léxico

- **Nova classe de token — `TK_OP_BITWISE`**: inspirada em C, reconhece os
  operadores bit a bit `&`, `|`, `^`, `~`, `<<` e `>>`. Antes só existiam `&&` e
  `||` (lógicos); agora o `&` e o `|` isolados (e os demais operadores bitwise)
  também são reconhecidos, totalizando **15 classes de token** no analisador
  (`token.h`, regra `OPERADORBIT` em `trab_1.l`).
- **Novas palavras reservadas**: `read` e `write`, usadas pelos comandos de
  leitura/escrita de dados exigidos na especificação do trabalho.
- **Comentários de bloco**: além do comentário de linha `//` já existente, foi
  adicionado suporte a comentários `/* ... */` via estado exclusivo do Flex
  (`%x COMENTARIO_BLOCO`), contando corretamente as quebras de linha internas.
- **Separação de erros léxicos**: os erros deixaram de ser inseridos na mesma
  lista dos tokens válidos. Agora existe uma lista encadeada própria
  (`ErroLexNode`, populada por `registrar_erro_lexico`) só para erros, impressa
  isoladamente na Tabela 3.

### 2.2 Três tabelas de saída

Cada execução grava um arquivo `saida_<fonte>.txt` com três seções:

- **Tabela 1** — Palavras reservadas, identificadores, literais, operadores e
  pontuação, nas colunas originais `Lexema | Token` (função `imprimir_tabela1`).
- **Tabela 2** — Tabela de Símbolos (função `tabela_simbolos_imprimir`, módulo
  `tabela_simbolos.c`): um registro por identificador único, com `Nome`, `Tipo`
  (inferido quando o identificador aparece logo após uma palavra reservada de
  tipo, como `int`/`float`/`string`), `1ª Linha` de ocorrência e número total de
  `Ocorrências`.
- **Tabela 3** — Erros léxicos, com `Lexema`, `Motivo`, `Linha` e `Coluna`
  (função `imprimir_tabela3`).

### 2.3 Analisador sintático (parser)

Implementado em `parser.c`/`parser.h`, como um parser descendente recursivo
LL(1) (com um ponto de lookahead extra apenas para desambiguar
`atribuição` vs. `chamada de função` vs. `incremento` quando o token atual é um
identificador). Ele:

- Recebe o vetor de tokens válidos já produzido pelo léxico (`vetor_tokens`,
  preenchido em `adicionar_token` durante o `yylex()`).
- Percorre esse vetor com um cursor (`pos`), sem reprocessar o texto-fonte.
- Para cada regra gramatical (ver seção 3) existe uma função `r_<regra>()` que
  consome os tokens esperados e devolve um nó de árvore sintática (`NoAST`).
- Erros sintáticos são registrados com linha/coluna do token problemático e o
  parser aplica **recuperação em modo pânico** (`sincronizar()`): avança até
  encontrar `;` (que é consumido, encerrando o comando) ou `}`/fim de arquivo
  (que não é consumido, para permitir que o bloco em aberto seja fechado
  corretamente), permitindo continuar a busca por mais erros em vez de parar no
  primeiro problema encontrado.
- Ao final, se não houver nenhum erro léxico **e** nenhum erro sintático, a
  árvore de análise sintática completa é gravada em `arvores_<fonte>.txt`, em
  formato de árvore de diretórios (semelhante ao comando `tree`), via
  `arvore_imprimir` (`arvore.c`).

### 2.4 Integração léxico ⇄ sintático

A integração acontece inteiramente em `main()` (dentro de `trab_1.l`), em uma
pipeline sequencial de duas fases sobre o mesmo arquivo-fonte:

```
arquivo-fonte
      │
      ▼
   yylex()  ──────────────►  TokenNode* (lista)  ──► Tabela 1 (imprimir_tabela1)
      │                           │
      │                           └──► tabela_simbolos_inserir() ──► Tabela 2
      │
      ├──► ErroLexNode* (lista) ──► Tabela 3 (imprimir_tabela3)
      │
      └──► vetor_tokens[] (array) ──► parser_iniciar() / parser_executar()
                                            │
                                            ├─ sem erros ──► arvore_imprimir() → arvores_<fonte>.txt
                                            └─ com erros ──► parser_imprimir_erros() → saida_<fonte>.txt
```

Ou seja, o Flex continua gerando **um único evento de varredura** (`yylex()`),
mas cada ação léxica agora alimenta três estruturas ao mesmo tempo: a lista de
tokens válidos (Tabela 1), a tabela de símbolos (Tabela 2) e, quando aplicável,
a lista de erros léxicos (Tabela 3). Paralelamente, toda ação que reconhece um
token válido também grava uma cópia compacta (lexema, tipo enumerado, linha,
coluna) no vetor `vetor_tokens`, que é a única estrutura que o parser enxerga —
o parser não tem nenhuma dependência do Flex, apenas do `token.h` e do vetor
pronto. Essa separação permite, por exemplo, trocar o lexer no futuro sem
alterar uma linha do parser.

O `main()` então decide o que escrever nos arquivos de saída combinando o
resultado das duas fases: a árvore só é gerada quando ambas as fases (léxica e
sintática) terminam sem erros, conforme exigido na especificação do trabalho.

## 3. Gramática e estruturas sintáticas implementadas

A gramática está descrita em EBNF (colchetes `[ ]` = opcional, chaves `{ }` =
zero ou mais repetições, `|` = alternativa). Há **30 regras/estruturas
sintáticas**, acima do mínimo de 20 pedido. Cada regra corresponde a uma função
`r_*` em `parser.c`.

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
| 21 | `chamada_funcao` | `identificador "(" [expressao { "," expressao }] ")"` | `r_chamada_funcao` |
| 22 | `lista_argumentos` | `expressao { "," expressao }` | (inline em `r_chamada_funcao`) |
| 23 | `expressao` | `expressao_logica` | `r_expressao` |
| 24 | `expressao_logica` | `expressao_bitwise { ("&&" \| "\|\|") expressao_bitwise }` | `r_expressao_logica` |
| 25 | `expressao_bitwise` | `expressao_relacional { ("&" \| "\|" \| "^" \| "<<" \| ">>") expressao_relacional }` | `r_expressao_bitwise` |
| 26 | `expressao_relacional` | `expressao_aritmetica [ ("==" \|"!=" \|">" \|"<" \|">=" \|"<=") expressao_aritmetica ]` | `r_expressao_relacional` |
| 27 | `expressao_aritmetica` | `termo { ("+" \| "-") termo }` | `r_expressao_aritmetica` |
| 28 | `termo` | `fator { ("*" \| "/") fator }` | `r_termo` |
| 29 | `fator` | `identificador \| chamada_funcao \| numero \| string \| char \| "(" expressao ")" \| ("!" \|"-" \|"~") fator` | `r_fator` |
| 30 | `numero` | `inteiro \| float` (resolvido diretamente pelo tipo do token léxico) | (inline em `r_fator`) |

### Explicação das estruturas por categoria (requisitos mínimos do trabalho)

- **Declaração de variáveis com tipos**: regras 8 e 9 (`declaracao_variavel`,
  `tipo`), cobrindo os 8 tipos suportados pela linguagem Pakao.
- **Atribuições**: regras 10–11 (`atribuicao`, `op_atribuicao`), incluindo as
  formas compostas `+=`, `-=`, `*=`, `/=`.
- **Operadores aritméticos, relacionais e lógicos combinados**: regras 23–29
  implementam uma cascata de precedência clássica
  (`lógico → bitwise → relacional → aritmético → termo → fator`), permitindo
  expressões como `(a + b) * 2 > 10 && (x & 1)`.
- **Estruturas condicionais** (`if` sozinho e `if+else`): regra 13.
- **Estruturas de repetição** (2+ tipos): regras 15–17 — `while`, `for` e
  `do...while` (três tipos, acima do mínimo de dois).
- **Strings**: reconhecidas como literal direto em `fator` (regra 29), com
  classe léxica `TK_STRING`.
- **Comentários**: tratados na fase léxica (`//` e `/* */`), por isso são
  descartados antes de chegar ao parser — não geram nó na árvore.
- **Leitura e escrita de dados**: regras 18–19 (`comando_leitura`,
  `comando_escrita`), usando as novas palavras reservadas `read`/`write`.
- **Retorno de função**: regra 20 (`comando_retorno`).
- **Inclusão de bibliotecas**: regra 2 (`declaracao_biblioteca`, palavra
  reservada `import`).
- **Blocos aninhados**: a regra 6 (`bloco`) é recursiva através de `comando`
  (regra 7, que pode ser outro `bloco`) e também é reaproveitada por
  `condicional` e por todos os `repeticao`, permitindo `if`/laços aninhados
  livremente, em qualquer profundidade.

## 4. Árvore sintática

A árvore gerada é uma **árvore de análise (parse tree) concreta**: cada
invocação de uma regra gramatical vira um nó interno rotulado com o nome da
regra (ex.: `DECLARACAO_VARIAVEL`, `LACO_WHILE`), e cada terminal consumido
(palavras-chave, operadores, identificadores, literais, pontuação) vira uma
folha com o próprio lexema. Isso torna a árvore auto-explicativa: dá para
seguir visualmente qual produção gerou qual trecho do código-fonte, sem
precisar de uma legenda separada.

Exemplo (trecho do `arvores_fonte1.txt` gerado para o `while` de `fonte1.txt`):

```
├── LACO_WHILE
│   ├── while
│   ├── (
│   ├── EXPRESSAO_RELACIONAL
│   │   ├── contador
│   │   ├── <=
│   │   └── 10
│   ├── )
│   └── BLOCO
│       ├── {
│       ├── COMANDO_INCREMENTO
│       │   ├── contador
│       │   ├── ++
│       │   └── ;
│       └── }
```

## 5. Tratamento de erros

- **Erros léxicos** (Tabela 3): caractere inválido, string não fechada e
  identificador malformado (começando por dígito) — mesma cobertura do
  Trabalho 1, agora isolada em sua própria tabela.
- **Erros sintáticos**: cada erro é reportado como
  `Erro sintatico (L:<linha>, C:<coluna>): esperado <X>, encontrado '<Y>'`,
  apontando exatamente o token que quebrou a expectativa da gramática. O
  `fonte2.txt` de teste contém, simultaneamente, erros léxicos (caractere `@`
  inválido, string não fechada, identificador `123variavel` malformado) e
  pelo menos três erros sintáticos (parêntese de `if` não fechado, `while` sem
  `(` de abertura, `;` faltando antes de `}`, entre outros), conforme exigido
  pela especificação do trabalho.

## 6. Como compilar e executar

```
flex trab_1.l
gcc lex.yy.c parser.c arvore.c tabela_simbolos.c -o a.exe
./a.exe
```

O programa pergunta o nome do arquivo-fonte (ex.: `fonte1.txt` ou
`fonte2.txt`), gera `saida_<fonte>.txt` (as três tabelas + relatório da análise
sintática) e, se o fonte não tiver nenhum erro, também `arvores_<fonte>.txt`
com a árvore sintática completa.
