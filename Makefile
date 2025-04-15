CC = gcc
CFLAGS = -Wall -Wextra -fPIC -g
LDFLAGS = -lrt -lpthread
LDLIBS = -lpthread -lm

servidor: servidor.c servicio.c
	$(CC) servidor.c servicio.c $(CFLAGS) $(LDFLAGS) -o servidor
