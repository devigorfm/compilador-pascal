#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"
#include "erros.h"

static const char *palavrasReservadas[] = {
    "program", "var", "begin", "end", "integer", "real", "boolean",
    "if", "then", "else", "while", "do", "writeln", "true", "false",
    "and", "or", "not", "div", "mod", "function", "procedure"
};

static const int TOTAL_RESERVADAS = sizeof(palavrasReservadas) / sizeof(palavrasReservadas[0]);

static char *fonte;
static int pos;
static int linha;
static int coluna;

static int ehPalavraReservada(const char *palavra) {
    for (int i = 0; i < TOTAL_RESERVADAS; i++) {
        if (strcmp(palavra, palavrasReservadas[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

static char atual(void) {
    return fonte[pos];
}

static char proximo(void) {
    if (fonte[pos] == '\0') return '\0';
    return fonte[pos + 1];
}

static void avancar(void) {
    if (fonte[pos] == '\0') return;
    if (fonte[pos] == '\n') {
        linha++;
        coluna = 1;
    } else {
        coluna++;
    }
    pos++;
}

// le o arquivo inteiro para a memoria, assim da para olhar o proximo caractere
static char *lerArquivo(FILE *arquivo) {
    int capacidadeTexto = 1024;
    int tamanho = 0;
    char *texto = malloc(capacidadeTexto);
    int c;

    if (texto == NULL) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }

    while ((c = fgetc(arquivo)) != EOF) {
        if (tamanho + 1 >= capacidadeTexto) {
            capacidadeTexto *= 2;
            char *novo = realloc(texto, capacidadeTexto);
            if (novo == NULL) {
                fprintf(stderr, "Memoria insuficiente\n");
                exit(1);
            }
            texto = novo;
        }
        texto[tamanho++] = (char)c;
    }
    texto[tamanho] = '\0';
    return texto;
}

static void adicionarToken(ListaTokens *lista, const char *lexema,
                           TipoToken tipo, int linhaToken, int colunaToken) {
    if (lista->total == lista->capacidade) {
        lista->capacidade = (lista->capacidade == 0) ? 64 : lista->capacidade * 2;
        Token *novo = realloc(lista->itens, lista->capacidade * sizeof(Token));
        if (novo == NULL) {
            fprintf(stderr, "Memoria insuficiente\n");
            exit(1);
        }
        lista->itens = novo;
    }
    Token *t = &lista->itens[lista->total];
    snprintf(t->lexema, sizeof(t->lexema), "%s", lexema);
    t->tipo = tipo;
    t->linha = linhaToken;
    t->coluna = colunaToken;
    lista->total++;
}

int analisarLexico(FILE *arquivo, ListaTokens *lista) {
    char lexema[100];
    int i;
    int erros = 0;

    lista->itens = NULL;
    lista->total = 0;
    lista->capacidade = 0;

    fonte = lerArquivo(arquivo);
    pos = 0;
    linha = 1;
    coluna = 1;

    while (atual() != '\0') {
        char c = atual();
        int linhaInicio = linha;
        int colunaInicio = coluna;

        // espacos e quebras de linha
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            avancar();
        }

        // comentario { ... }
        else if (c == '{') {
            avancar();
            while (atual() != '}' && atual() != '\0') {
                avancar();
            }
            if (atual() == '\0') {
                registrarErro("LEXICO", linhaInicio, colunaInicio, "{", "comentario nao fechado");
                erros++;
            } else {
                avancar();
            }
        }

        // comentario (* ... *)
        else if (c == '(' && proximo() == '*') {
            avancar();
            avancar();
            while (atual() != '\0' && !(atual() == '*' && proximo() == ')')) {
                avancar();
            }
            if (atual() == '\0') {
                registrarErro("LEXICO", linhaInicio, colunaInicio, "(*", "comentario nao fechado");
                erros++;
            } else {
                avancar();
                avancar();
            }
        }

        // identificador ou palavra reservada
        else if (isalpha((unsigned char)c) || c == '_') {
            i = 0;
            while (isalnum((unsigned char)atual()) || atual() == '_') {
                if (i < 99) lexema[i++] = (char)tolower((unsigned char)atual());
                avancar();
            }
            lexema[i] = '\0';

            if (ehPalavraReservada(lexema)) {
                adicionarToken(lista, lexema, TK_PR, linhaInicio, colunaInicio);
            } else {
                adicionarToken(lista, lexema, TK_ID, linhaInicio, colunaInicio);
            }
        }

        // numero inteiro ou real
        else if (isdigit((unsigned char)c)) {
            int ehReal = 0;
            i = 0;
            while (isdigit((unsigned char)atual())) {
                if (i < 99) lexema[i++] = atual();
                avancar();
            }
            if (atual() == '.' && isdigit((unsigned char)proximo())) {
                ehReal = 1;
                if (i < 99) lexema[i++] = '.';
                avancar();
                while (isdigit((unsigned char)atual())) {
                    if (i < 99) lexema[i++] = atual();
                    avancar();
                }
            }

            // numero colado em letras, ex: 12abc
            if (isalpha((unsigned char)atual()) || atual() == '_') {
                while (isalnum((unsigned char)atual()) || atual() == '_') {
                    if (i < 99) lexema[i++] = atual();
                    avancar();
                }
                lexema[i] = '\0';
                registrarErro("LEXICO", linhaInicio, colunaInicio, lexema, "numero malformado");
                erros++;
            } else {
                lexema[i] = '\0';
                adicionarToken(lista, lexema, ehReal ? TK_NUM_REAL : TK_NUM_INT,
                               linhaInicio, colunaInicio);
            }
        }

        // texto entre apostrofos
        else if (c == '\'') {
            i = 0;
            lexema[i++] = '\'';
            avancar();
            while (atual() != '\'' && atual() != '\n' && atual() != '\0') {
                if (i < 97) lexema[i++] = atual();
                avancar();
            }
            if (atual() == '\'') {
                lexema[i++] = '\'';
                lexema[i] = '\0';
                avancar();
                adicionarToken(lista, lexema, TK_TEXTO, linhaInicio, colunaInicio);
            } else {
                lexema[i] = '\0';
                registrarErro("LEXICO", linhaInicio, colunaInicio, lexema, "texto nao fechado");
                erros++;
            }
        }

        // operadores de dois caracteres
        else if ((c == ':' && proximo() == '=') ||
                 (c == '<' && (proximo() == '=' || proximo() == '>')) ||
                 (c == '>' && proximo() == '=')) {
            lexema[0] = c;
            lexema[1] = proximo();
            lexema[2] = '\0';
            avancar();
            avancar();
            adicionarToken(lista, lexema, TK_OP, linhaInicio, colunaInicio);
        }

        // operadores de um caractere
        else if (strchr("+-*/=<>", c) != NULL) {
            lexema[0] = c;
            lexema[1] = '\0';
            avancar();
            adicionarToken(lista, lexema, TK_OP, linhaInicio, colunaInicio);
        }

        // delimitadores
        else if (strchr(";:,.()", c) != NULL) {
            lexema[0] = c;
            lexema[1] = '\0';
            avancar();
            adicionarToken(lista, lexema, TK_DELIM, linhaInicio, colunaInicio);
        }

        else {
            lexema[0] = c;
            lexema[1] = '\0';
            avancar();
            registrarErro("LEXICO", linhaInicio, colunaInicio, lexema, "caractere invalido");
            erros++;
        }
    }

    // marca o fim da lista para o parser
    adicionarToken(lista, "fim do arquivo", TK_EOF, linha, coluna);

    free(fonte);
    return erros;
}

const char *nomeTipoToken(TipoToken tipo) {
    switch (tipo) {
        case TK_PR:       return "PR";
        case TK_ID:       return "ID";
        case TK_NUM_INT:  return "NUM_INT";
        case TK_NUM_REAL: return "NUM_REAL";
        case TK_TEXTO:    return "TEXTO";
        case TK_OP:       return "OP";
        case TK_DELIM:    return "DELIM";
        case TK_EOF:      return "EOF";
    }
    return "?";
}

void imprimirTabelaTokens(const ListaTokens *lista) {
    printf("\nTABELA DE SIMBOLOS INICIAL\n");
    printf("%-20s %-10s %-6s %s\n", "LEXEMA", "TOKEN", "LINHA", "COLUNA");
    for (int k = 0; k < lista->total; k++) {
        const Token *t = &lista->itens[k];
        if (t->tipo == TK_EOF) continue;
        printf("%-20s %-10s %-6d %d\n", t->lexema, nomeTipoToken(t->tipo), t->linha, t->coluna);
    }
}

void liberarTokens(ListaTokens *lista) {
    free(lista->itens);
    lista->itens = NULL;
    lista->total = 0;
    lista->capacidade = 0;
}
