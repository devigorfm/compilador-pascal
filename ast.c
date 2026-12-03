#include <stdio.h>
#include <stdlib.h>
#include "ast.h"

No *criarNo(TipoNo tipo, const char *valor, int linha, int coluna) {
    No *no = malloc(sizeof(No));
    if (no == NULL) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }
    no->tipo = tipo;
    snprintf(no->valor, sizeof(no->valor), "%s", valor ? valor : "");
    no->tipoDado = TIPO_VAZIO;
    no->linha = linha;
    no->coluna = coluna;
    no->filhos = NULL;
    no->totalFilhos = 0;
    no->capacidade = 0;
    return no;
}

void adicionarFilho(No *pai, No *filho) {
    if (pai == NULL || filho == NULL) return;

    if (pai->totalFilhos == pai->capacidade) {
        pai->capacidade = (pai->capacidade == 0) ? 4 : pai->capacidade * 2;
        No **novo = realloc(pai->filhos, pai->capacidade * sizeof(No *));
        if (novo == NULL) {
            fprintf(stderr, "Memoria insuficiente\n");
            exit(1);
        }
        pai->filhos = novo;
    }
    pai->filhos[pai->totalFilhos++] = filho;
}

const char *nomeTipoDado(TipoDado tipo) {
    switch (tipo) {
        case TIPO_INTEGER: return "integer";
        case TIPO_REAL:    return "real";
        case TIPO_BOOLEAN: return "boolean";
        case TIPO_TEXTO:   return "texto";
        case TIPO_VAZIO:   return "-";
        case TIPO_ERRO:    return "erro";
    }
    return "?";
}

static const char *nomeNo(TipoNo tipo) {
    switch (tipo) {
        case NO_PROGRAMA:     return "PROGRAMA";
        case NO_DECL_VAR:     return "DECL_VAR";
        case NO_FUNCAO:       return "FUNCAO";
        case NO_PROCEDIMENTO: return "PROCEDIMENTO";
        case NO_PARAM:        return "PARAM";
        case NO_BLOCO:        return "BLOCO";
        case NO_ATRIBUICAO:   return "ATRIBUICAO";
        case NO_IF:           return "IF";
        case NO_WHILE:        return "WHILE";
        case NO_CHAMADA:      return "CHAMADA";
        case NO_WRITELN:      return "WRITELN";
        case NO_BINARIO:      return "BINARIO";
        case NO_UNARIO:       return "UNARIO";
        case NO_ID:           return "ID";
        case NO_NUM_INT:      return "NUM_INT";
        case NO_NUM_REAL:     return "NUM_REAL";
        case NO_TEXTO:        return "TEXTO";
        case NO_BOOLEANO:     return "BOOLEANO";
    }
    return "?";
}

// recursiva: imprime o no e depois os filhos com mais indentacao
void imprimirArvore(const No *no, int nivel) {
    if (no == NULL) return;

    for (int i = 0; i < nivel; i++) {
        printf("  ");
    }
    printf("%s", nomeNo(no->tipo));
    if (no->valor[0] != '\0' && no->tipo != NO_IF && no->tipo != NO_WHILE &&
        no->tipo != NO_WRITELN) {
        printf(" %s", no->valor);
    }
    if (no->tipo == NO_DECL_VAR || no->tipo == NO_PARAM || no->tipo == NO_FUNCAO) {
        printf(" : %s", nomeTipoDado(no->tipoDado));
    }
    printf("\n");

    for (int i = 0; i < no->totalFilhos; i++) {
        imprimirArvore(no->filhos[i], nivel + 1);
    }
}

void liberarArvore(No *no) {
    if (no == NULL) return;
    for (int i = 0; i < no->totalFilhos; i++) {
        liberarArvore(no->filhos[i]);
    }
    free(no->filhos);
    free(no);
}
