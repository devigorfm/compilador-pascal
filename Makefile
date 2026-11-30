CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -g

OBJETOS = main.o

compilador: $(OBJETOS)
	$(CC) $(CFLAGS) -o compilador $(OBJETOS)

main.o: main.c 
	$(CC) $(CFLAGS) -c main.c

clean:
	rm -f $(OBJETOS) compilador compilador.exe

.PHONY: clean
