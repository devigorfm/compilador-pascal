#ifndef AST_H
#define AST_H

typedef enum {
    TIPO_INTEGER,
    TIPO_REAL,
    TIPO_BOOLEAN,
    TIPO_TEXTO,
    TIPO_VAZIO,
    TIPO_ERRO
} TipoDado;

typedef enum {
    NO_PROGRAMA,
    NO_DECL_VAR,
    NO_FUNCAO,
    NO_PROCEDIMENTO,
    NO_PARAM,
    NO_BLOCO,
    NO_ATRIBUICAO,
    NO_IF,
    NO_WHILE,
    NO_CHAMADA,
    NO_WRITELN,
    NO_BINARIO,
    NO_UNARIO,
    NO_ID,
    NO_NUM_INT,
    NO_NUM_REAL,
    NO_TEXTO,
    NO_BOOLEANO
} TipoNo;

typedef struct No {
    TipoNo tipo;
    char valor[100];
    TipoDado tipoDado;
    int linha;
    int coluna;
    struct No **filhos;
    int totalFilhos;
    int capacidade;
} No;

No *criarNo(TipoNo tipo, const char *valor, int linha, int coluna);
void adicionarFilho(No *pai, No *filho);
void imprimirArvore(const No *no, int nivel);
void liberarArvore(No *no);
const char *nomeTipoDado(TipoDado tipo);

#endif
