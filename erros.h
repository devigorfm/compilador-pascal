#ifndef ERROS_H
#define ERROS_H

typedef struct {
    char fase[12];
    int linha;
    int coluna;
    char lexema[100];
    char descricao[200];
} Erro;

void registrarErro(const char *fase, int linha, int coluna,
                   const char *lexema, const char *descricao);
int totalErros(void);
void imprimirTabelaErros(void);
void liberarErros(void);

#endif
