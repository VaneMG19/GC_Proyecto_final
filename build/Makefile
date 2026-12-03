# Compilar en Linux o MSYS2: make
CC = gcc
CFLAGS = -std=c99 -Wall
FUENTES = ../src/juego.c

juego: $(FUENTES)
	$(CC) $(CFLAGS) $(FUENTES) -o juego -lglut -lGLU -lGL -lm

limpiar:
	rm -f juego juego.exe
