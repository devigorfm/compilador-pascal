# Compilador Pascal em C

Analisador lexico, sintatico e semantico para um subconjunto da linguagem Pascal.
Trabalho da disciplina de Compiladores - Universidade FUMEC.

## Andamento

- [x] Leitura do arquivo-fonte
- [ ] Analise lexica
- [ ] Analise sintatica (declaracoes, comandos e expressoes) e AST
- [ ] Funcoes e procedimentos no analisador sintatico
- [ ] Tabela de simbolos com hash e escopos
- [ ] Verificacao de tipos e de chamadas de funcao

## Como compilar

```
make
```

No Windows com MinGW: `mingw32-make`. Sem make:

```
gcc -std=c99 -Wall -Wextra -o compilador main.c
```

## Como executar

```
./compilador testes/valido.pas
```

No Windows: `.\compilador.exe testes\valido.pas`

## Estrutura

| Arquivo | Responsabilidade |
|---|---|
| `main.c` | Le o arquivo passado por argumento e chama as fases |
