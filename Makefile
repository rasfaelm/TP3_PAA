CC = gcc
CFLAGS = -Wall -Wextra -std=c99

cifra: main.c cifra.c cifra.h
	$(CC) $(CFLAGS) -o cifra main.c cifra.c

run: cifra
	./cifra

clean:
	rm -f cifra