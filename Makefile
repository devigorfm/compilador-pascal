CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -g

OBJETOS = main.o lexer.o erros.o

compilador: $(OBJETOS)
	$(CC) $(CFLAGS) -o compilador $(OBJETOS)

main.o: main.c lexer.h erros.h
	$(CC) $(CFLAGS) -c main.c

lexer.o: lexer.c lexer.h erros.h
	$(CC) $(CFLAGS) -c lexer.c

erros.o: erros.c erros.h
	$(CC) $(CFLAGS) -c erros.c

clean:
	rm -f $(OBJETOS) compilador compilador.exe

.PHONY: clean
