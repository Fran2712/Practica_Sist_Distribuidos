CC = gcc
CFLAGS = -Wall -Wextra -fPIC -g
LDFLAGS = -lrt -lpthread
LDLIBS = -lpthread -lm

servidor: servidor.c almacen.c
	$(CC) servidor.c almacen.c $(CFLAGS) $(LDFLAGS) -o servidor
