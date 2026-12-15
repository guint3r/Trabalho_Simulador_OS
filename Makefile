# Makefile para Linux/macOS (no Windows, use o projeto simulador.dev no Dev-C++)

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -pedantic

MODULOS = utils.o processos.o escalonador.o memoria.o dispositivos.o arquivos.o
BIN     = simulador

.PHONY: all test clean

all: $(BIN)

$(BIN): main.o $(MODULOS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c *.h
	$(CC) $(CFLAGS) -c $< -o $@

tests/test_unidade: tests/test_unidade.c $(MODULOS)
	$(CC) $(CFLAGS) -I. -o $@ $^ -lm

test: $(BIN) tests/test_unidade
	./tests/test_unidade
	./tests/test_integracao.sh

clean:
	rm -f *.o $(BIN) tests/test_unidade
