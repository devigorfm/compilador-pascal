#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>

typedef enum {
    TK_PR,
    TK_ID,
    TK_NUM_INT,
    TK_NUM_REAL,
    TK_TEXTO,
    TK_OP,
    TK_DELIM,
    TK_EOF
} TipoToken;

typedef struct {
    char lexema[100];
    TipoToken tipo;
    int linha;
    int coluna;
} Token;

typedef struct {
    Token *itens;
    int total;
    int capacidade;
} ListaTokens;

int analisarLexico(FILE *arquivo, ListaTokens *lista);
void imprimirTabelaTokens(const ListaTokens *lista);
const char *nomeTipoToken(TipoToken tipo);
void liberarTokens(ListaTokens *lista);

#endif
