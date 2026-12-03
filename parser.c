#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include "parser.h"
#include "erros.h"

// Parser descendente recursivo (LL(1)): cada regra da gramatica e uma funcao.
// A gramatica completa esta no README.

static const ListaTokens *tokens;
static int posicao;
static jmp_buf pontoDeRetorno;

static No *bloco(void);
static No *comando(void);
static No *expressao(void);
static No *subprograma(void);

static const Token *atual(void) {
    return &tokens->itens[posicao];
}

static void avancar(void) {
    if (atual()->tipo != TK_EOF) {
        posicao++;
    }
}

static int eh(const char *lexema) {
    return atual()->tipo != TK_TEXTO && strcmp(atual()->lexema, lexema) == 0;
}

static int ehTipo(TipoToken tipo) {
    return atual()->tipo == tipo;
}

// registra o erro e volta para o setjmp em analisarSintatico
static void erroSintatico(const char *esperado) {
    char descricao[200];
    snprintf(descricao, sizeof(descricao), "esperado %s, encontrado '%s'",
             esperado, atual()->lexema);
    registrarErro("SINTATICO", atual()->linha, atual()->coluna, atual()->lexema, descricao);
    longjmp(pontoDeRetorno, 1);
}

static const Token *consumir(const char *lexema) {
    if (!eh(lexema)) {
        char esperado[64];
        snprintf(esperado, sizeof(esperado), "'%s'", lexema);
        erroSintatico(esperado);
    }
    const Token *t = atual();
    avancar();
    return t;
}

static const Token *consumirID(void) {
    if (!ehTipo(TK_ID)) {
        erroSintatico("um identificador");
    }
    const Token *t = atual();
    avancar();
    return t;
}

/* ---------- declaracoes ---------- */

static TipoDado tipo(void) {
    if (eh("integer")) { avancar(); return TIPO_INTEGER; }
    if (eh("real"))    { avancar(); return TIPO_REAL; }
    if (eh("boolean")) { avancar(); return TIPO_BOOLEAN; }
    erroSintatico("um tipo (integer, real ou boolean)");
    return TIPO_ERRO;
}

// le "a, b, c : integer" e cria um no para cada nome
static void listaIdsComTipo(No *pai, TipoNo tipoDoNo) {
    No *novos[100];
    int total = 0;

    for (;;) {
        const Token *id = consumirID();
        if (total < 100) {
            novos[total++] = criarNo(tipoDoNo, id->lexema, id->linha, id->coluna);
        }
        if (!eh(",")) break;
        avancar();
    }

    consumir(":");
    TipoDado td = tipo();

    for (int i = 0; i < total; i++) {
        novos[i]->tipoDado = td;
        adicionarFilho(pai, novos[i]);
    }
}

static void declaracoesVar(No *pai) {
    if (!eh("var")) return;
    avancar();
    do {
        listaIdsComTipo(pai, NO_DECL_VAR);
        consumir(";");
    } while (ehTipo(TK_ID));
}

static void parametros(No *subprog) {
    consumir("(");
    listaIdsComTipo(subprog, NO_PARAM);
    while (eh(";")) {
        avancar();
        listaIdsComTipo(subprog, NO_PARAM);
    }
    consumir(")");
}

static No *subprograma(void) {
    int ehFuncao = eh("function");
    const Token *inicio = atual();
    avancar();

    const Token *nome = consumirID();
    No *no = criarNo(ehFuncao ? NO_FUNCAO : NO_PROCEDIMENTO,
                     nome->lexema, inicio->linha, inicio->coluna);

    if (eh("(")) {
        parametros(no);
    }
    if (ehFuncao) {
        consumir(":");
        no->tipoDado = tipo();
    }
    consumir(";");

    declaracoesVar(no);
    while (eh("function") || eh("procedure")) {
        adicionarFilho(no, subprograma());
    }
    adicionarFilho(no, bloco());
    consumir(";");
    return no;
}

/* ---------- comandos ---------- */

static void argumentos(No *chamada) {
    consumir("(");
    if (!eh(")")) {
        adicionarFilho(chamada, expressao());
        while (eh(",")) {
            avancar();
            adicionarFilho(chamada, expressao());
        }
    }
    consumir(")");
}

static No *bloco(void) {
    const Token *inicio = consumir("begin");
    No *no = criarNo(NO_BLOCO, "", inicio->linha, inicio->coluna);

    adicionarFilho(no, comando());
    while (eh(";")) {
        avancar();
        adicionarFilho(no, comando());
    }
    if (!eh("end")) {
        erroSintatico("';' ou 'end'");
    }
    avancar();
    return no;
}

// then, else e do sempre precisam de um no, mesmo que o comando seja vazio
static No *comandoObrigatorio(void) {
    const Token *t = atual();
    No *c = comando();
    if (c == NULL) {
        c = criarNo(NO_BLOCO, "", t->linha, t->coluna);
    }
    return c;
}

static No *comando(void) {
    const Token *t = atual();

    if (ehTipo(TK_ID)) {
        avancar();
        if (eh(":=")) {
            avancar();
            No *atrib = criarNo(NO_ATRIBUICAO, t->lexema, t->linha, t->coluna);
            adicionarFilho(atrib, expressao());
            return atrib;
        }
        No *chamada = criarNo(NO_CHAMADA, t->lexema, t->linha, t->coluna);
        if (eh("(")) {
            argumentos(chamada);
        } else if (!eh(";") && !eh("end") && !eh("else")) {
            erroSintatico("':=' ou '('");
        }
        return chamada;
    }

    if (eh("if")) {
        avancar();
        No *no = criarNo(NO_IF, "if", t->linha, t->coluna);
        adicionarFilho(no, expressao());
        consumir("then");
        adicionarFilho(no, comandoObrigatorio());
        if (eh("else")) {
            avancar();
            adicionarFilho(no, comandoObrigatorio());
        }
        return no;
    }

    if (eh("while")) {
        avancar();
        No *no = criarNo(NO_WHILE, "while", t->linha, t->coluna);
        adicionarFilho(no, expressao());
        consumir("do");
        adicionarFilho(no, comandoObrigatorio());
        return no;
    }

    if (eh("writeln")) {
        avancar();
        No *no = criarNo(NO_WRITELN, "writeln", t->linha, t->coluna);
        if (eh("(")) {
            argumentos(no);
        }
        return no;
    }

    if (eh("begin")) {
        return bloco();
    }

    return NULL;   // comando vazio
}

/* ---------- expressoes ----------
   fator -> termo -> expressaoSimples -> expressao
   quanto mais funda a funcao, maior a precedencia do operador */

static No *fator(void) {
    const Token *t = atual();

    if (ehTipo(TK_NUM_INT)) {
        avancar();
        return criarNo(NO_NUM_INT, t->lexema, t->linha, t->coluna);
    }
    if (ehTipo(TK_NUM_REAL)) {
        avancar();
        return criarNo(NO_NUM_REAL, t->lexema, t->linha, t->coluna);
    }
    if (ehTipo(TK_TEXTO)) {
        avancar();
        return criarNo(NO_TEXTO, t->lexema, t->linha, t->coluna);
    }
    if (eh("true") || eh("false")) {
        avancar();
        return criarNo(NO_BOOLEANO, t->lexema, t->linha, t->coluna);
    }
    if (eh("not")) {
        avancar();
        No *no = criarNo(NO_UNARIO, "not", t->linha, t->coluna);
        adicionarFilho(no, fator());
        return no;
    }
    if (eh("(")) {
        avancar();
        No *dentro = expressao();
        consumir(")");
        return dentro;
    }
    if (ehTipo(TK_ID)) {
        avancar();
        if (eh("(")) {
            No *chamada = criarNo(NO_CHAMADA, t->lexema, t->linha, t->coluna);
            argumentos(chamada);
            return chamada;
        }
        return criarNo(NO_ID, t->lexema, t->linha, t->coluna);
    }

    erroSintatico("um valor, variavel ou '('");
    return NULL;
}

static No *termo(void) {
    No *esquerda = fator();
    while (eh("*") || eh("/") || eh("div") || eh("mod") || eh("and")) {
        const Token *op = atual();
        avancar();
        No *no = criarNo(NO_BINARIO, op->lexema, op->linha, op->coluna);
        adicionarFilho(no, esquerda);
        adicionarFilho(no, fator());
        esquerda = no;
    }
    return esquerda;
}

static No *expressaoSimples(void) {
    No *esquerda;
    if (eh("+") || eh("-")) {
        const Token *op = atual();
        avancar();
        esquerda = criarNo(NO_UNARIO, op->lexema, op->linha, op->coluna);
        adicionarFilho(esquerda, termo());
    } else {
        esquerda = termo();
    }
    while (eh("+") || eh("-") || eh("or")) {
        const Token *op = atual();
        avancar();
        No *no = criarNo(NO_BINARIO, op->lexema, op->linha, op->coluna);
        adicionarFilho(no, esquerda);
        adicionarFilho(no, termo());
        esquerda = no;
    }
    return esquerda;
}

static No *expressao(void) {
    No *esquerda = expressaoSimples();
    if (eh("=") || eh("<>") || eh("<") || eh("<=") || eh(">") || eh(">=")) {
        const Token *op = atual();
        avancar();
        No *no = criarNo(NO_BINARIO, op->lexema, op->linha, op->coluna);
        adicionarFilho(no, esquerda);
        adicionarFilho(no, expressaoSimples());
        return no;
    }
    return esquerda;
}

/* ---------- programa ---------- */

static No *programa(void) {
    const Token *inicio = consumir("program");
    const Token *nome = consumirID();
    No *raiz = criarNo(NO_PROGRAMA, nome->lexema, inicio->linha, inicio->coluna);
    consumir(";");

    declaracoesVar(raiz);
    while (eh("function") || eh("procedure")) {
        adicionarFilho(raiz, subprograma());
    }
    adicionarFilho(raiz, bloco());
    consumir(".");

    if (!ehTipo(TK_EOF)) {
        erroSintatico("fim do arquivo depois do 'end.'");
    }
    return raiz;
}

No *analisarSintatico(const ListaTokens *lista) {
    tokens = lista;
    posicao = 0;

    // se acontecer um erro sintatico, o longjmp volta para ca
    if (setjmp(pontoDeRetorno) != 0) {
        return NULL;
    }
    return programa();
}
