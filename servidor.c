#include <stdio.h>
#include <stddef.h>
#include <pthread.h>
#include <bits/pthreadtypes.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

// Constantes para las operaciones
#define OP_QUIT 1
#define OP_REGISTER 2
#define OP_UNREGISTER 3
#define OP_CONNECT 4
#define OP_PUBLISH 5
#define OP_DELETE 6
#define OP_LIST_USERS 7
#define OP_LIST_CONTENTS 8
#define OP_DISCONNECT 9
#define OP_GET_FILE 10


// Función para enviar un mensaje a través de un socket
int sendMessage(int socket, char *buffer, int len) {
    int r;
    int l = len;

    do {
        r = write(socket, buffer, l); // Enviar datos
        l = l - r;
        buffer = buffer + r;
    } while ((l > 0) && (r >= 0));

    if (r < 0)
        return (-1); // Error
    else
        return (0); // Mensaje enviado completamente
}

// Función para recibir un mensaje a través de un socket
int recvMessage(int socket, char *buffer, int len) {
    int r;
    int l = len;

    do {
        r = read(socket, buffer, l); // Recibir datos
        l = l - r;
        buffer = buffer + r;
    } while ((l > 0) && (r >= 0));

    if (r < 0)
        return (-1); // Error
    else
        return (0); // Mensaje recibido completamente
}

int comando_a_codigo(const char *comando) {
    if (strcmp(comando, "QUIT") == 0) return OP_QUIT;
    else if (strcmp(comando, "REGISTER") == 0) return OP_REGISTER;
    else if (strcmp(comando, "UNREGISTER") == 0) return OP_UNREGISTER;
    else if (strcmp(comando, "CONNECT") == 0) return OP_CONNECT;
    else if (strcmp(comando, "PUBLISH") == 0) return OP_PUBLISH;
    else if (strcmp(comando, "DELETE") == 0) return OP_DELETE;
    else if (strcmp(comando, "LIST_USERS") == 0) return OP_LIST_USERS;
    else if (strcmp(comando, "LIST_CONTENTS") == 0) return OP_LIST_CONTENTS;
    else if (strcmp(comando, "DISCONNECT") == 0) return OP_DISCONNECT;
    else if (strcmp(comando, "GET_FILE") == 0) return OP_GET_FILE;
    else return -1;  // Código inválido
}

// Mutex y condición para sincronización
pthread_mutex_t peticion_mutex;
pthread_cond_t peticion_copiada;
int mensaje_copiado = 0;

// Sockets
int sd; // Socket servidor

// Función para recibir los campos de una petición, uno a uno
int recibirCampos(struct petRes *peticion, int socket_fd) {
    
    return 0; // Éxito
}

// Función para procesar una petición
void tratarPeticion(int operacion) {
    switch (operacion) {
        case OP_QUIT:
            
            
            break;
    
        case OP_REGISTER:
            
            // lógica de registro
            break;
    
        case OP_UNREGISTER:
            
            // lógica para eliminar usuario
            break;
    
        case OP_CONNECT:
            
            // lógica de conexión
            break;
    
        case OP_PUBLISH:
            
            // lógica de publicación
            break;
    
        case OP_DELETE:
            
            // lógica de borrado
            break;
    
        case OP_LIST_USERS:
            
            // lógica para listar usuarios
            break;
    
        case OP_LIST_CONTENTS:
            
            // lógica para listar publicaciones
            break;
    
        case OP_DISCONNECT:
            
            // lógica para desconexión
            break;
    
        case OP_GET_FILE:
            
            // lógica para descargar o visualizar archivo
            break;
    
        default:
            
            break;
    }
}

// Función ejecutada por cada hilo para tratar una petición
void *hilo_tratarPeticion(void *arg) {
    int response;
    pthread_mutex_lock(&peticion_mutex);
    int* sock  = (int *)arg;
    int sc = *sock;
    mensaje_copiado = 1;
    pthread_cond_signal(&peticion_copiada);
    pthread_mutex_unlock(&peticion_mutex);
    
    int32_t len_operacion;
    if (recvMessage(sc, (char *)&len_operacion, sizeof(int32_t)) < 0) {
        fprintf(stderr, "Error al recibir el mensaje\n");
        response = -1; // TODO revisar valor
    }
    len_operacion = ntohl(len_operacion);

    char *operacion[len_operacion];
    if (recvMessage(sc, operacion, len_operacion) < 0) {
        fprintf(stderr, "Error al recibir el contenido de value1\n");
        return -1; // Error
    }
    operacion[len_operacion] = '\0'; // Asegurar terminación nula
    
    int codigo_operacion = comando_a_codigo(operacion);
    if (codigo_operacion == -1) {
        fprintf(stderr, "Error: comando no válido\n");
        response = -1; // TODO revisar valor
    }

    tratarPeticion(codigo_operacion);

    // ENVIA RESPONSE

    // Cerrar el socket y liberar memoria
    if (close(sc) == -1) {
        perror("Error al cerrar el socket");
    }
    pthread_exit((void *)(intptr_t)1);
}

// Función principal
int main(int argc, char *argv[]) {
    // Verificar que se pasa el puerto como argumento
    if (argc != 2) {
        printf("Uso: %s <puerto>\n", argv[0]);
        return -1;
    }

    // Crear el socket del servidor
    struct sockaddr_in server_addr;
    if ((sd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        printf("Error en la creación del socket");
        return (-1);
    }

    // Configurar el socket
    bzero((char *)&server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(atoi(argv[1]));

    // Asignar la dirección del servidor
    int ret = bind(sd, (struct sockaddr *)&server_addr, sizeof(server_addr));
    if (ret == -1) {
        printf("Error en la asignación de la dirección del servidor");
        return (-1);
    }

    // Escuchar conexiones entrantes
    ret = listen(sd, SOMAXCONN);
    if (ret == -1) {
        printf("Error en listen\n");
        return -1;
    }

    printf("s> init server %s:%s\n", inet_ntoa(server_addr.sin_addr), argv[1]);

    // Inicializar mutex y atributos de hilos
    pthread_attr_t attr;
    pthread_t thid;
    pthread_mutex_init(&peticion_mutex, NULL);
    pthread_cond_init(&peticion_copiada, NULL);
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    while (1) {
        printf("s>");
        // Bucle infinito para recibir peticiones   
        struct sockaddr_in client_addr;
        socklen_t size = sizeof(client_addr);

        // Aceptar conexión entrante
        int sc = accept(sd, (struct sockaddr *)&client_addr, (socklen_t *)&size);
        if (sc == -1) {
            printf("Error en accept\n");
            return -1;
        }

        // Crear un hilo para tratar la petición
        if (pthread_create(&thid, &attr, hilo_tratarPeticion, &sc) == 0) {
            pthread_mutex_lock(&peticion_mutex);
            while (mensaje_copiado == 0) {
                pthread_cond_wait(&peticion_copiada, &peticion_mutex);
            }
            mensaje_copiado = 0;
            pthread_mutex_unlock(&peticion_mutex);
        } else {
            perror("Error al crear el hilo");
            return -2;
        }

        pthread_detach(thid); // Desvincular el hilo para limpieza automática
    }

    return 0;
}