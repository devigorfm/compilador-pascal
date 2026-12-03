#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantic.h"
#include "erros.h"

// Regras de tipos e escopos da analise semantica do Pascal.
#define TAMANHO_HASH 31
#define MAX_PARAMETROS 20

typedef enum {
    CAT_PROGRAMA,
    CAT_VARIAVEL,
    CAT_PARAMETRO,
    CAT_FUNCAO,
    CAT_PROCEDIMENTO
} Categoria;

typedef struct Simbolo {
    char nome[100];
    Categoria categoria;
    TipoDado tipo;
    int linha;
    char escopo[100];
    int totalParametros;
    TipoDado tiposParametros[MAX_PARAMETROS];
    struct Simbolo *proximoNaGaveta;
} Simbolo;

// cada escopo tem sua tabela hash e aponta para o escopo de fora (pilha)
typedef struct Escopo {
    char nome[100];
    Simbolo *gavetas[TAMANHO_HASH];
    struct Escopo *anterior;
} Escopo;

static Escopo *topo = NULL;

// lista com todos os simbolos declarados, para imprimir a tabela no final
static Simbolo **todos = NULL;
static int totalTodos = 0;
static int capacidadeTodos = 0;

// funcao sendo analisada (o retorno e feito atribuindo ao nome dela)
static Simbolo *subprogramaAtual = NULL;

/* ---------- tabela hash e pilha de escopos ---------- */

static unsigned int hash(const char *nome) {
    unsigned int h = 0;
    while (*nome) {
        h = h * 31 + (unsigned char)*nome;
        nome++;
    }
    return h % TAMANHO_HASH;
}

static void abrirEscopo(const char *nome) {
    Escopo *e = malloc(sizeof(Escopo));
    if (e == NULL) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }
    snprintf(e->nome, sizeof(e->nome), "%s", nome);
    for (int i = 0; i < TAMANHO_HASH; i++) {
        e->gavetas[i] = NULL;
    }
    e->anterior = topo;
    topo = e;
}

static void fecharEscopo(void) {
    Escopo *e = topo;
    topo = e->anterior;
    free(e);
}

static Simbolo *buscarNoEscopoAtual(const char *nome) {
    Simbolo *s = topo->gavetas[hash(nome)];
    while (s != NULL) {
        if (strcmp(s->nome, nome) == 0) return s;
        s = s->proximoNaGaveta;
    }
    return NULL;
}

// procura do escopo mais interno ate o global
static Simbolo *buscar(const char *nome) {
    for (Escopo *e = topo; e != NULL; e = e->anterior) {
        Simbolo *s = e->gavetas[hash(nome)];
        while (s != NULL) {
            if (strcmp(s->nome, nome) == 0) return s;
            s = s->proximoNaGaveta;
        }
    }
    return NULL;
}

static Simbolo *inserir(const char *nome, Categoria categoria, TipoDado tipo, int linha) {
    Simbolo *s = malloc(sizeof(Simbolo));
    if (s == NULL) {
        fprintf(stderr, "Memoria insuficiente\n");
        exit(1);
    }
    snprintf(s->nome, sizeof(s->nome), "%s", nome);
    s->categoria = categoria;
    s->tipo = tipo;
    s->linha = linha;
    snprintf(s->escopo, sizeof(s->escopo), "%s", topo->nome);
    s->totalParametros = 0;

    unsigned int g = hash(nome);
    s->proximoNaGaveta = topo->gavetas[g];
    topo->gavetas[g] = s;

    if (totalTodos == capacidadeTodos) {
        capacidadeTodos = (capacidadeTodos == 0) ? 32 : capacidadeTodos * 2;
        Simbolo **novo = realloc(todos, capacidadeTodos * sizeof(Simbolo *));
        if (novo == NULL) {
            fprintf(stderr, "Memoria insuficiente\n");
            exit(1);
        }
        todos = novo;
    }
    todos[totalTodos++] = s;
    return s;
}

/* ---------- tipos ---------- */

static void erroSemantico(const No *no, const char *descricao) {
    registrarErro("SEMANTICO", no->linha, no->coluna, no->valor, descricao);
}

static int ehNumerico(TipoDado t) {
    return t == TIPO_INTEGER || t == TIPO_REAL;
}

// integer pode ir para real, o contrario nao
// TIPO_ERRO e aceito para nao repetir o mesmo erro varias vezes
static int compativel(TipoDado destino, TipoDado origem) {
    if (destino == TIPO_ERRO || origem == TIPO_ERRO) return 1;
    if (destino == origem) return 1;
    if (destino == TIPO_REAL && origem == TIPO_INTEGER) return 1;
    return 0;
}

static TipoDado tipoExpressao(const No *e);

static TipoDado verificarChamada(const No *chamada, int emExpressao) {
    char msg[200];
    Simbolo *s = buscar(chamada->valor);

    if (s == NULL) {
        snprintf(msg, sizeof(msg), "funcao ou procedimento '%s' nao declarado", chamada->valor);
        erroSemantico(chamada, msg);
        for (int i = 0; i < chamada->totalFilhos; i++) {
            tipoExpressao(chamada->filhos[i]);
        }
        return TIPO_ERRO;
    }

    if (s->categoria != CAT_FUNCAO && s->categoria != CAT_PROCEDIMENTO) {
        snprintf(msg, sizeof(msg), "'%s' nao e uma funcao nem um procedimento", chamada->valor);
        erroSemantico(chamada, msg);
        return TIPO_ERRO;
    }

    int procedimentoEmExpressao = emExpressao && s->categoria == CAT_PROCEDIMENTO;
    if (procedimentoEmExpressao) {
        snprintf(msg, sizeof(msg), "procedimento '%s' nao devolve valor", chamada->valor);
        erroSemantico(chamada, msg);
    }

// Confere se a chamada recebeu a quantidade esperada de argumentos.
    if (chamada->totalFilhos != s->totalParametros) {
        snprintf(msg, sizeof(msg), "'%s' espera %d argumento(s), mas recebeu %d",
                 chamada->valor, s->totalParametros, chamada->totalFilhos);
        erroSemantico(chamada, msg);
    }

    for (int i = 0; i < chamada->totalFilhos; i++) {
        TipoDado t = tipoExpressao(chamada->filhos[i]);
        if (i < s->totalParametros && !compativel(s->tiposParametros[i], t)) {
            snprintf(msg, sizeof(msg), "argumento %d de '%s' deve ser %s, mas recebeu %s",
                     i + 1, chamada->valor, nomeTipoDado(s->tiposParametros[i]), nomeTipoDado(t));
            erroSemantico(chamada, msg);
        }
    }

    return procedimentoEmExpressao ? TIPO_ERRO : s->tipo;
}

// calcula o tipo de baixo para cima: primeiro os filhos, depois o operador
static TipoDado tipoExpressao(const No *e) {
    char msg[200];

    switch (e->tipo) {
        case NO_NUM_INT:  return TIPO_INTEGER;
        case NO_NUM_REAL: return TIPO_REAL;
        case NO_TEXTO:    return TIPO_TEXTO;
        case NO_BOOLEANO: return TIPO_BOOLEAN;

        case NO_ID: {
            Simbolo *s = buscar(e->valor);
            if (s == NULL) {
                snprintf(msg, sizeof(msg), "variavel '%s' nao declarada", e->valor);
                erroSemantico(e, msg);
                return TIPO_ERRO;
            }
            // funcao sem argumentos pode ser chamada sem parenteses
            if (s->categoria == CAT_FUNCAO || s->categoria == CAT_PROCEDIMENTO) {
                return verificarChamada(e, 1);
            }
            if (s->categoria == CAT_PROGRAMA) {
                snprintf(msg, sizeof(msg), "'%s' e o nome do programa, nao uma variavel", e->valor);
                erroSemantico(e, msg);
                return TIPO_ERRO;
            }
            return s->tipo;
        }

        case NO_CHAMADA:
            return verificarChamada(e, 1);

        case NO_UNARIO: {
            TipoDado t = tipoExpressao(e->filhos[0]);
            if (t == TIPO_ERRO) return TIPO_ERRO;
            if (strcmp(e->valor, "not") == 0) {
                if (t != TIPO_BOOLEAN) {
                    snprintf(msg, sizeof(msg), "operador 'not' exige boolean, mas recebeu %s",
                             nomeTipoDado(t));
                    erroSemantico(e, msg);
                    return TIPO_ERRO;
                }
                return TIPO_BOOLEAN;
            }
            if (!ehNumerico(t)) {
                snprintf(msg, sizeof(msg), "operador '%s' exige numero, mas recebeu %s",
                         e->valor, nomeTipoDado(t));
                erroSemantico(e, msg);
                return TIPO_ERRO;
            }
            return t;
        }

        case NO_BINARIO: {
            TipoDado a = tipoExpressao(e->filhos[0]);
            TipoDado b = tipoExpressao(e->filhos[1]);
            const char *op = e->valor;

            if (a == TIPO_ERRO || b == TIPO_ERRO) return TIPO_ERRO;

            if (strcmp(op, "+") == 0 || strcmp(op, "-") == 0 || strcmp(op, "*") == 0) {
                if (ehNumerico(a) && ehNumerico(b)) {
                    return (a == TIPO_INTEGER && b == TIPO_INTEGER) ? TIPO_INTEGER : TIPO_REAL;
                }
            } else if (strcmp(op, "/") == 0) {
                if (ehNumerico(a) && ehNumerico(b)) return TIPO_REAL;
            } else if (strcmp(op, "div") == 0 || strcmp(op, "mod") == 0) {
                if (a == TIPO_INTEGER && b == TIPO_INTEGER) return TIPO_INTEGER;
            } else if (strcmp(op, "and") == 0 || strcmp(op, "or") == 0) {
                if (a == TIPO_BOOLEAN && b == TIPO_BOOLEAN) return TIPO_BOOLEAN;
            } else if (strcmp(op, "=") == 0 || strcmp(op, "<>") == 0) {
                if ((ehNumerico(a) && ehNumerico(b)) || a == b) return TIPO_BOOLEAN;
            } else {
                if (ehNumerico(a) && ehNumerico(b)) return TIPO_BOOLEAN;
            }

            snprintf(msg, sizeof(msg), "tipos incompativeis no operador '%s' (%s e %s)",
                     op, nomeTipoDado(a), nomeTipoDado(b));
            erroSemantico(e, msg);
            return TIPO_ERRO;
        }

        default:
            return TIPO_ERRO;
    }
}

/* ---------- comandos ---------- */

static void visitarComando(const No *c) {
    char msg[200];
    if (c == NULL) return;

    switch (c->tipo) {
        case NO_BLOCO:
            for (int i = 0; i < c->totalFilhos; i++) {
                visitarComando(c->filhos[i]);
            }
            break;

        case NO_ATRIBUICAO: {
            Simbolo *s = buscar(c->valor);
            TipoDado tipoValor = tipoExpressao(c->filhos[0]);
            TipoDado destino;

            if (s == NULL) {
                snprintf(msg, sizeof(msg), "variavel '%s' nao declarada", c->valor);
                erroSemantico(c, msg);
                break;
            }
            if (s->categoria == CAT_VARIAVEL || s->categoria == CAT_PARAMETRO) {
                destino = s->tipo;
            } else if (s->categoria == CAT_FUNCAO && s == subprogramaAtual) {
                destino = s->tipo;
            } else {
                snprintf(msg, sizeof(msg), "'%s' nao pode receber atribuicao", c->valor);
                erroSemantico(c, msg);
                break;
            }

            if (!compativel(destino, tipoValor)) {
                if (s->categoria == CAT_FUNCAO) {
                    snprintf(msg, sizeof(msg), "retorno incorreto: funcao '%s' deve retornar %s, mas o valor e %s",
                             c->valor, nomeTipoDado(destino), nomeTipoDado(tipoValor));
                    erroSemantico(c, msg);
                } else {
                    snprintf(msg, sizeof(msg), "tipos incompativeis na atribuicao: '%s' e %s, mas o valor e %s",
                             c->valor, nomeTipoDado(destino), nomeTipoDado(tipoValor));
                    erroSemantico(c, msg);
                }
            }
            break;
        }

        case NO_IF:
        case NO_WHILE: {
            TipoDado t = tipoExpressao(c->filhos[0]);
            if (t != TIPO_BOOLEAN && t != TIPO_ERRO) {
                snprintf(msg, sizeof(msg), "a condicao do %s deve ser boolean, mas e %s",
                         c->valor, nomeTipoDado(t));
                erroSemantico(c, msg);
            }
            for (int i = 1; i < c->totalFilhos; i++) {
                visitarComando(c->filhos[i]);
            }
            break;
        }

        case NO_CHAMADA:
            verificarChamada(c, 0);
            break;

        case NO_WRITELN:
            for (int i = 0; i < c->totalFilhos; i++) {
                tipoExpressao(c->filhos[i]);
            }
            break;

        default:
            break;
    }
}

/* ---------- declaracoes ---------- */

static void declarar(const No *no, Categoria categoria) {
    // Evita redeclarar nomes dentro do mesmo escopo.
    Simbolo *existente = buscarNoEscopoAtual(no->valor);
    if (existente != NULL) {
        char msg[200];
        snprintf(msg, sizeof(msg), "'%s' ja foi declarado neste escopo (linha %d)",
                 no->valor, existente->linha);
        erroSemantico(no, msg);
        return;
    }
    inserir(no->valor, categoria, no->tipoDado, no->linha);
}

static void visitarSubprograma(const No *no);

static void visitarCorpo(const No *no) {
    for (int i = 0; i < no->totalFilhos; i++) {
        const No *f = no->filhos[i];
        switch (f->tipo) {
            case NO_PARAM:        declarar(f, CAT_PARAMETRO); break;
            case NO_DECL_VAR:     declarar(f, CAT_VARIAVEL);  break;
            case NO_FUNCAO:
            case NO_PROCEDIMENTO: visitarSubprograma(f);      break;
            case NO_BLOCO:        visitarComando(f);          break;
            default: break;
        }
    }
}

static void visitarSubprograma(const No *no) {
    Categoria categoria = (no->tipo == NO_FUNCAO) ? CAT_FUNCAO : CAT_PROCEDIMENTO;
    Simbolo *s = NULL;

    // o nome da funcao fica no escopo de fora, para quem chama enxergar
    Simbolo *existente = buscarNoEscopoAtual(no->valor);
    if (existente != NULL) {
        char msg[200];
        snprintf(msg, sizeof(msg), "'%s' ja foi declarado neste escopo (linha %d)",
                 no->valor, existente->linha);
        erroSemantico(no, msg);
    } else {
        s = inserir(no->valor, categoria, no->tipoDado, no->linha);
        for (int i = 0; i < no->totalFilhos; i++) {
            if (no->filhos[i]->tipo == NO_PARAM && s->totalParametros < MAX_PARAMETROS) {
                s->tiposParametros[s->totalParametros++] = no->filhos[i]->tipoDado;
            }
        }
    }

    // parametros e variaveis locais ficam num escopo novo
    abrirEscopo(no->valor);
    Simbolo *anterior = subprogramaAtual;
    subprogramaAtual = s;

    visitarCorpo(no);

    subprogramaAtual = anterior;
    fecharEscopo();
}

int analisarSemantico(No *raiz) {
    int errosAntes = totalErros();

    abrirEscopo("global");
    inserir(raiz->valor, CAT_PROGRAMA, TIPO_VAZIO, raiz->linha);
    visitarCorpo(raiz);
    fecharEscopo();

    return totalErros() - errosAntes;
}

/* ---------- impressao ---------- */

static const char *nomeCategoria(Categoria c) {
    switch (c) {
        case CAT_PROGRAMA:     return "programa";
        case CAT_VARIAVEL:     return "variavel";
        case CAT_PARAMETRO:    return "parametro";
        case CAT_FUNCAO:       return "funcao";
        case CAT_PROCEDIMENTO: return "procedimento";
    }
    return "?";
}

void imprimirTabelaSimbolos(void) {
    printf("\nTABELA DE SIMBOLOS\n");
    printf("%-16s %-13s %-9s %-14s %-6s %s\n",
           "NOME", "CATEGORIA", "TIPO", "ESCOPO", "LINHA", "PARAMETROS");
    for (int i = 0; i < totalTodos; i++) {
        Simbolo *s = todos[i];
        printf("%-16s %-13s %-9s %-14s %-6d", s->nome, nomeCategoria(s->categoria),
               nomeTipoDado(s->tipo), s->escopo, s->linha);
        if (s->categoria == CAT_FUNCAO || s->categoria == CAT_PROCEDIMENTO) {
            printf(" (");
            for (int p = 0; p < s->totalParametros; p++) {
                printf("%s%s", p > 0 ? ", " : "", nomeTipoDado(s->tiposParametros[p]));
            }
            printf(")");
        }
        printf("\n");
    }
}

void liberarSemantico(void) {
    for (int i = 0; i < totalTodos; i++) {
        free(todos[i]);
    }
    free(todos);
    todos = NULL;
    totalTodos = 0;
    capacidadeTodos = 0;
}
