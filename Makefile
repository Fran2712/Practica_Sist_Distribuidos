CC = gcc
CFLAGS = -Wall -fPIC -g -I/usr/include/tirpc
LDFLAGS = -lrt -lpthread -ltirpc

# Archivos
SERVER_OBJS = servicio_svc.o servicio_xdr.o servicio_server.o
CLIENT_OBJS = servidor.o almacen.o servicio_xdr.o servicio_clnt.o

# Objetivo por defecto
all: servicio_server servidor

# Compilación del servidor RPC
servicio_server: $(SERVER_OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

# Compilación del cliente
servidor: $(CLIENT_OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)

# Regla general para compilar .c a .o
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Limpieza
clean:
	rm -f servicio_server servidor *.o
