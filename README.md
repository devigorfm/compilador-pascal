# Compilador Pascal em C

Compilador desenvolvido em C para a linguagem Pascal, feito para a Atividade Autoinstrucional da disciplina de Compiladores da Universidade FUMEC.

## Membros

- Aline Aparecida Fernandes Madeira
- Gustavo Santos Simões
- Igor Fagundes Martins

## Como compilar

```
make
```

No Windows com MinGW, use `mingw32-make`. Sem o make:

```
gcc -std=c99 -Wall -Wextra -o compilador main.c lexer.c parser.c ast.c erros.c
```

## Como executar

```
./compilador testes/valido.pas
```

No Windows: `.\compilador.exe testes\valido.pas`

## Arquivos

| Arquivo | Descrição |
|---|---|
| `main.c` | Lê o arquivo passado por argumento e chama as análises |
| `lexer.c / lexer.h` | Análise léxica |
| `parser.c / parser.h` | Análise sintática |
| `ast.c / ast.h` | Árvore sintática abstrata (AST) |
| `erros.c / erros.h` | Tabela de erros |
| `testes/` | Arquivos Pascal usados nos testes |

## Análise léxica

Reconhece palavras reservadas, identificadores, números inteiros e reais, textos, operadores, delimitadores e comentários (`{ }` e `(* *)`).

A saída é a tabela de símbolos inicial (lexema, token, linha e coluna) e a tabela de erros. Erros léxicos detectados: caractere inválido, número malformado, texto não fechado e comentário não fechado, cada um com linha e coluna.

## Análise sintática

Analisador descendente recursivo (LL(1)): cada regra da gramática é uma função em `parser.c`. Se o programa pertence à gramática, a árvore sintática abstrata (AST) é impressa de forma indentada. O analisador para no primeiro erro sintático e informa a linha, a coluna, o que era esperado e o que foi encontrado.

Gramática (EBNF):

```
programa      = "program" ID ";" [declVars] bloco "." ;
declVars      = "var" declVar {declVar} ;
declVar       = listaIds ":" tipo ";" ;
listaIds      = ID {"," ID} ;
tipo          = "integer" | "real" | "boolean" ;
bloco         = "begin" comando {";" comando} "end" ;
comando       = ID ":=" expressao
              | "if" expressao "then" comando ["else" comando]
              | "while" expressao "do" comando
              | "writeln" [argumentos]
              | bloco
              | vazio ;
argumentos    = "(" [expressao {"," expressao}] ")" ;
expressao     = expSimples [opRelacional expSimples] ;
expSimples    = ["+" | "-"] termo {("+" | "-" | "or") termo} ;
termo         = fator {("*" | "/" | "div" | "mod" | "and") fator} ;
fator         = NUM_INT | NUM_REAL | TEXTO | "true" | "false"
              | "not" fator | "(" expressao ")" | ID ;
opRelacional  = "=" | "<>" | "<" | "<=" | ">" | ">=" ;
```
