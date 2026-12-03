CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -g

OBJETOS = main.o lexer.o parser.o ast.o semantic.o erros.o

compilador: $(OBJETOS)
	$(CC) $(CFLAGS) -o compilador $(OBJETOS)

main.o: main.c lexer.h parser.h ast.h semantic.h erros.h
	$(CC) $(CFLAGS) -c main.c

lexer.o: lexer.c lexer.h erros.h
	$(CC) $(CFLAGS) -c lexer.c

parser.o: parser.c parser.h lexer.h ast.h erros.h
	$(CC) $(CFLAGS) -c parser.c

ast.o: ast.c ast.h
	$(CC) $(CFLAGS) -c ast.c

semantic.o: semantic.c semantic.h ast.h erros.h
	$(CC) $(CFLAGS) -c semantic.c

erros.o: erros.c erros.h
	$(CC) $(CFLAGS) -c erros.c

clean:
	rm -f $(OBJETOS) compilador compilador.exe

.PHONY: clean
