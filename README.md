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
gcc -std=c99 -Wall -Wextra -o compilador main.c lexer.c erros.c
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
| `erros.c / erros.h` | Tabela de erros |
| `testes/` | Arquivos Pascal usados nos testes |

## Análise léxica

Reconhece palavras reservadas, identificadores, números inteiros e reais, textos, operadores, delimitadores e comentários (`{ }` e `(* *)`).

A saída é a tabela de símbolos inicial (lexema, token, linha e coluna) e a tabela de erros. Erros léxicos detectados: caractere inválido, número malformado, texto não fechado e comentário não fechado, cada um com linha e coluna.
