/*
 * Compilador Pascal - Compiladores (FUMEC)
 * Integrantes:
 *   Aline Aparecida Fernandes Madeira
 *   Gustavo Santos Simoes
 *   Igor Fagundes Martins
 */
#include <stdio.h>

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

    int letra;
    int linha = 1;

    while ((letra = fgetc(arquivo)) != EOF) {
        putchar(letra);
        if (letra == '\n') {
            linha++;
        }
    }

    fclose(arquivo);
    printf("\nArquivo lido com sucesso.\n");
    return 0;
}
