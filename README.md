# Compilador Pascal em C

Compilador desenvolvido em C para a linguagem Pascal, feito para a Atividade Autoinstrucional da disciplina de Compiladores da Universidade FUMEC.

Por enquanto o programa lê o arquivo-fonte passado por argumento e mostra o seu conteúdo.

## Membros

- Aline Aparecida Fernandes Madeira
- Gustavo Santos Simões
- Igor Fagundes Martins

## Como compilar

```
make
```

No Windows com MinGW, use `mingw32-make`. Sem o make:

```
gcc -std=c99 -Wall -Wextra -o compilador main.c
```

## Como executar

```
./compilador testes/valido.pas
```

No Windows: `.\compilador.exe testes\valido.pas`

## Arquivos

| Arquivo | Descrição |
|---|---|
| `main.c` | Lê o arquivo passado por argumento e mostra o conteúdo |
| `testes/` | Arquivos Pascal usados nos testes |
