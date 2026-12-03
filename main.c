/*
 * Compilador Pascal - Compiladores (FUMEC)
 * Integrantes:
 *   Aline Aparecida Fernandes Madeira
 *   Gustavo Santos Simoes
 *   Igor Fagundes Martins
 */
#include <stdio.h>
#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "semantic.h"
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
    int errosLexicos = analisarLexico(arquivo, &tokens);
    fclose(arquivo);
    imprimirTabelaTokens(&tokens);

    No *arvore = NULL;

    // cada fase so roda se a anterior nao teve erro
    if (errosLexicos > 0) {
        printf("\nErros lexicos encontrados. Analise sintatica nao executada.\n");
    } else {
        printf("\n========== ANALISE SINTATICA ==========\n");
        arvore = analisarSintatico(&tokens);

        if (arvore == NULL) {
            printf("\nO programa nao pertence a gramatica. Analise semantica nao executada.\n");
        } else {
            printf("\nO programa pertence a gramatica.\n");
            printf("\nARVORE SINTATICA ABSTRATA\n");
            imprimirArvore(arvore, 0);

            printf("\n========== ANALISE SEMANTICA ==========\n");
            analisarSemantico(arvore);
            imprimirTabelaSimbolos();
        }
    }

    imprimirTabelaErros();

    int total = totalErros();
    if (total == 0) {
        printf("\nCompilacao concluida sem erros.\n");
    } else {
        printf("\nCompilacao terminou com %d erro(s).\n", total);
    }

    liberarArvore(arvore);
    liberarSemantico();
    liberarTokens(&tokens);
    liberarErros();

    return (total == 0) ? 0 : 1;
}
