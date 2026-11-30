/*
 * Compilador Pascal - Compiladores (FUMEC)
 * Integrantes:
 *   Aline Aparecida Fernandes Madeira
 *   Gustavo Santos Simoes
 *   Igor Fagundes Martins
 */
#include <stdio.h>
#include "lexer.h"
#include "erros.h"

int main(int argc, char *argv[]) {
    if (argc != 2) {
        printf("Uso: %s arquivo.pas\n", argv[0]);
        return 1;
    }

    FILE *arquivo = fopen(argv[1], "r");
    if (arquivo == NULL) {
        printf("Erro: nao foi possivel abrir o arquivo '%s'\n", argv[1]);
        return 1;
    }

    printf("========== ANALISE LEXICA ==========\n");
    ListaTokens tokens;
    analisarLexico(arquivo, &tokens);
    fclose(arquivo);
    imprimirTabelaTokens(&tokens);

    imprimirTabelaErros();

    int total = totalErros();
    if (total == 0) {
        printf("\nAnalise concluida sem erros.\n");
    } else {
        printf("\nAnalise terminou com %d erro(s).\n", total);
    }

    liberarTokens(&tokens);
    liberarErros();

    return (total == 0) ? 0 : 1;
}
