FLAGS = -Wall -Wextra

PROGRAM = teste

OBJETOS = main.o fila.o mercado.o pilha.o lista.o

all: $(PROGRAM)

$(PROGRAM): $(OBJETOS)
	gcc $(FLAGS) $(OBJETOS) -o teste

main.o: main.c fila.h mercado.h pilha.h lista.h types.h
	gcc $(FLAGS) -c main.c

fila.o: fila.c fila.h lista.h types.h
	gcc $(FLAGS) -c fila.c

mercado.o: mercado.c mercado.h fila.h lista.h types.h
	gcc $(FLAGS) -c mercado.c

pilha.o: pilha.c pilha.h lista.h types.h
	gcc $(FLAGS) -c pilha.c

lista.o: lista.c lista.h types.h
	gcc $(FLAGS) -c lista.c

clean:
	rm -f $(OBJETOS) $(PROGRAM)

run: $(PROGRAM)
	./$(PROGRAM)