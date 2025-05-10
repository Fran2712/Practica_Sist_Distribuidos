// ./servidor 8082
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
#include "almacen.h" 
#include "servicio.h"

// Constantes para las operaciones
#define OP_QUIT 1
#define OP_REGISTER 2
#define OP_UNREGISTER 3
#define OP_CONNECT 4
#define OP_PUBLISH 5
#define OP_DELETE 6
#define OP_LIST_USERS 7
#define OP_LIST_CONTENT 8
#define OP_DISCONNECT 9
#define OP_GET_FILE 10

// Mutex y condición para sincronización
pthread_mutex_t pet_mutex;
pthread_cond_t pet_copiada;
int mensaje_copiado = 0;

struct pet {
    int operacion_cod;
    char operacion[15];
    char username[256];
    char username_a_buscar[256];
    char filename[256];
    char description[256];
    char ip[16];
    int puerto;
    int response;
};

struct client_info *clientes = NULL;
int num_clientes = 0;

char **filelist = NULL;
int num_files = 0;

struct hilo_args {
    int sc;
    struct sockaddr_in client_addr;
};

// Sockets
int sd; // Socket servidor

// COMUNICACION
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
// Función para recibir un entero de 32 bits
int recibirInt32(int sc, int32_t *valor) {
    if (recvMessage(sc, (char *)valor, sizeof(int32_t)) < 0) {
        //fprintf(stderr, "Error al recibir int32_t\n");
        return -1;
    }
    *valor = ntohl(*valor);  // Si es necesario convertir de red a host
    return 0;
}
// Función para enviar un entero de 32 bits
int enviarInt32(int sc, int *valor) {
    int32_t respuesta = htonl(*valor); // Convertir de host a red
    if (sendMessage(sc, (char *) &respuesta, sizeof(int32_t)) < 0) {
        //fprintf(stderr, "Error al recibir int32_t\n");
        return -1;
    }
    return 0;
}
// Función para recibir una cadena de caracteres
int recibirCadena(int socket, int longitud, char* buffer) {
    if (!buffer) {
        //fprintf(stderr, "Error al reservar memoria para la cadena\n");
        return -1;
    }

    if (recvMessage(socket, buffer, longitud) < 0) {
        //fprintf(stderr, "Error al recibir el contenido de la cadena\n");
        return -1;
    }

    buffer[longitud] = '\0';  // Asegurar terminación nula
    return 0;
}
// Función para enviar una cadena de caracteres
int enviarCadena(int socket, int longitud, char* buffer) {
    if (!buffer) {
        //fprintf(stderr, "Error al reservar memoria para la cadena\n");
        return -1;
    }

    if (sendMessage(socket, buffer, longitud) < 0) {
        //fprintf(stderr, "Error al recibir el contenido de la cadena\n");
        return -1;
    }
    return 0;
}
// Función para convertir un comando a su código correspondiente
int comando_a_codigo(const char *comando) {
    if (strcmp(comando, "QUIT") == 0) return OP_QUIT; // No es necesario
    else if (strcmp(comando, "REGISTER") == 0) return OP_REGISTER;
    else if (strcmp(comando, "UNREGISTER") == 0) return OP_UNREGISTER;
    else if (strcmp(comando, "CONNECT") == 0) return OP_CONNECT;
    else if (strcmp(comando, "PUBLISH") == 0) return OP_PUBLISH;
    else if (strcmp(comando, "DELETE") == 0) return OP_DELETE;
    else if (strcmp(comando, "LIST_USERS") == 0) return OP_LIST_USERS;
    else if (strcmp(comando, "LIST_CONTENT") == 0) return OP_LIST_CONTENT;
    else if (strcmp(comando, "DISCONNECT") == 0) return OP_DISCONNECT;
    else if (strcmp(comando, "GET_FILE") == 0) return OP_GET_FILE;
    else return -1;  // Código inválido
}
// Función para recibir los campos de la petición
// Recibe los campos necesarios dependiendo de la operación
int recibirCampos(int sc, struct pet *pet) {
    int32_t len_filename;
    int32_t len_username;
    int32_t len_description;
    int32_t port;
    int rtr_func;
    switch (pet->operacion_cod) {
        case OP_QUIT:
            break;
    
        case OP_CONNECT:
            // Recibe el nombre de usuario
            // Recibe la longitud del char* que indica el username
            rtr_func = recibirInt32(sc, &len_username);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica el username
            recibirCadena(sc, len_username, pet->username);
            // Recibe el puerto donde el cliente escucha
            recibirInt32(sc,  &port);
            pet->puerto = (int) port;
            break;
        case OP_UNREGISTER:
        case OP_REGISTER:
            // Recibe el nombre de usuario
            // Recibe la longitud del char* que indica el username
            rtr_func = recibirInt32(sc, &len_username);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica el username
            recibirCadena(sc, len_username, pet->username);
            
            break;
    
        case OP_PUBLISH:
            rtr_func = recibirInt32(sc, &len_username);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica el username
            recibirCadena(sc, len_username, pet->username);
            // Recibe la longitud del char* que indica el filename
            rtr_func = recibirInt32(sc, &len_filename);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica el filename
            recibirCadena(sc, len_filename, pet->filename);
            // Recibe la longitud del char* que indica la description
            rtr_func = recibirInt32(sc, &len_description);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica la description
            recibirCadena(sc, len_description, pet->description);
            break;
    
        case OP_DELETE:
            rtr_func = recibirInt32(sc, &len_username);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica el username
            recibirCadena(sc, len_username, pet->username);

            rtr_func = recibirInt32(sc, &len_filename);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica el filename
            recibirCadena(sc, len_filename, pet->filename);
            // lógica de borrado
            break;
    
        case OP_LIST_USERS:
            rtr_func = recibirInt32(sc, &len_username);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica el username
            recibirCadena(sc, len_username, pet->username);
            break;
    
        case OP_LIST_CONTENT:
            // Recibe el nombre de usuario de quien realiaza la consulta
            rtr_func = recibirInt32(sc, &len_username);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica el username
            recibirCadena(sc, len_username, pet->username);
            // Recibe el nombre de usuario a buscar
            rtr_func = recibirInt32(sc, &len_username);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica el username
            recibirCadena(sc, len_username, pet->username_a_buscar);
            break;
    
        case OP_DISCONNECT:
            rtr_func = recibirInt32(sc, &len_username);
            if (rtr_func < 0) {
                //fprintf(stderr, "Error al recibir la longitud del username\n");
                free(pet);
                pthread_exit((void *)(intptr_t)1); // TODO revisar valor
            }
            // Recibe la cadena que indica el username
            recibirCadena(sc, len_username, pet->username);
            break;
    
        case OP_GET_FILE:
            // GET_FILE < user_name > < remote_file_name > < local_file_name >
            // lógica para descargar o visualizar archivo
            break;
    
        default:
            
            break;
    }
    return 0;

}

// Función para procesar una petición
void tratarpet(int operacion, struct pet *pet) {
    int as;
    switch (operacion) {
        case OP_QUIT:
            
            
            break;
    
        case OP_REGISTER:
            as = registerClient(pet->username);
            pet->response = as;
            break;
    
        case OP_UNREGISTER:
            as = unregisterClient(pet->username);
            pet->response = as;
            break;
    
        case OP_CONNECT:
            as = connectClient(pet->username, pet->puerto, pet->ip);
            pet->response = as;
            // lógica de conexión
            break;
    
        case OP_PUBLISH:
            as = publishFile(pet->username, pet->filename, pet->description);
            pet->response = as;
            // lógica de publicación
            break;
    
        case OP_DELETE:
            as = deleteFile(pet->username, pet->filename);
            pet->response = as;
            // lógica de borrado
            break;
    
        case OP_LIST_USERS:
            free(clientes);
            num_clientes = 0;
            
            as = listUsers(pet->username, &clientes, &num_clientes);
            pet->response = as;
            // lógica para listar usuarios
            break;
    
        case OP_LIST_CONTENT:
            free(filelist);
            num_files = 0;
            as = listContent(pet->username, pet->username_a_buscar, &filelist, &num_files);
            pet->response = as;
            // lógica para listar publicaciones
            break;
    
        case OP_DISCONNECT:
            as = disconnectClient(pet->username);
            pet->response = as;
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
void *hilo_tratarpet(void *arg) {
    int resp;
    struct pet *pet = malloc(sizeof(struct pet));

    pthread_mutex_lock(&pet_mutex);
    struct hilo_args *args = (struct hilo_args *)arg;
    int sc = args->sc;
    mensaje_copiado = 1;
    char *ip = inet_ntoa(args->client_addr.sin_addr);
    pthread_cond_signal(&pet_copiada);
    pthread_mutex_unlock(&pet_mutex);

    strncpy(pet->ip, ip, sizeof(pet->ip) - 1);
    pet->ip[sizeof(pet->ip) - 1] = '\0';  // Asegura terminación nula

    // Recibe la longitud del char* que indica la operación
    int32_t len_operacion;
    int rtr_func = recibirInt32(sc, &len_operacion);
    if (rtr_func < 0) {
        //fprintf(stderr, "Error al recibir la longitud de la operación\n");
        free(pet);
        pthread_exit((void *)(intptr_t)1); // TODO revisar valor
    }
    // Recibe la cadena que indica la operación
    recibirCadena(sc, len_operacion, pet->operacion);
    // Transforma la cadena a un código de operación
    pet->operacion_cod = comando_a_codigo(pet->operacion);
    if (pet->operacion_cod == -1) {
        //fprintf(stderr, "Error: comando no válido\n");
        resp = -1; // TODO revisar valor
    }
    // Recibe la datetime de la operacion.
    int32_t len_datetime;
    rtr_func = recibirInt32(sc, &len_datetime);
    if (rtr_func < 0) {
        //fprintf(stderr, "Error al recibir la longitud de la datetime\n");
        free(pet);
        pthread_exit((void *)(intptr_t)1); // TODO revisar valor
    }
    if (len_datetime == 415) {
        // ERROR DEL SERVICIO WEB
        free(pet);
        pthread_exit((void *)(intptr_t)1); // TODO revisar valor
    }
    // Recibe la cadena que indica la datetime
    char datetime[len_datetime + 1]; // +1 para el terminador nulo
    recibirCadena(sc, len_datetime, datetime);
    // Recibe los campos necesarios dependiendo de la operacion
    rtr_func = recibirCampos(sc, pet);
    if (rtr_func < 0) {
        //fprintf(stderr, "Error al recibir los campos de la operación\n");
        free(pet);
        pthread_exit((void *)(intptr_t)1); // TODO revisar valor
    }
    // Realiza la operacion correspondiente a cada operacion
    tratarpet(pet->operacion_cod, pet);
    // ENVIA RESPONSE
    char response = (char) pet->response;
    enviarCadena(sc, 1, &response);
    // Enviar los campos necesarios dependiendo de la operacion
    if (pet->response == 0) {
        if (pet->operacion_cod == OP_LIST_USERS) {
            // Enviar lista de usuarios
            enviarInt32(sc, &num_clientes);
            for (int i = 0; i < num_clientes; i++) {
                // Enviar la longitud del nombre de usuario y la cadena del usuario
                int temp = strlen(clientes[i].username);
                enviarInt32(sc, &temp);
                enviarCadena(sc, strlen(clientes[i].username), clientes[i].username);

                // Enviar el puerto
                enviarInt32(sc, &clientes[i].puerto);

                // Enviar la longitud de la IP y la cadena de la IP
                temp = strlen(clientes[i].ip);
                enviarInt32(sc, &temp);
                enviarCadena(sc, strlen(clientes[i].ip), clientes[i].ip);
            }
        }else if (pet->operacion_cod == OP_LIST_CONTENT) {
            // Enviar lista de archivos
            enviarInt32(sc, &num_files);
            for (int i = 0; i < num_files; i++) {
                // Enviar la longitud del nombre de archivo y la cadena del archivo
                int temp = strlen(filelist[i]);
                enviarInt32(sc, &temp);
                enviarCadena(sc, strlen(filelist[i]), filelist[i]);
            }
        }
    } 
    // Cerrar el socket y liberar memoria
    if (close(sc) == -1) {
        perror("Error al cerrar el socket");
    }
    printf("s> OPERATION %s FROM %s %s\n", pet->operacion, pet->username, datetime);

    char *ip_t = getenv("LOG_RPC_IP");
    if (ip_t == NULL) {
        //printf("Variable  LOG RPC IP no definida\n");
        free(pet);
        pthread_exit((void *)(intptr_t)resp);
    }
    CLIENT *clnt;
    clnt = clnt_create(ip_t, SERVICIORPC, SERVICIORPCVER, "tcp");
    enum clnt_stat retval = peticion_1(pet->username, pet->operacion, pet->filename, datetime, &resp, clnt);
    if (retval != RPC_SUCCESS) {
        clnt_perror(clnt, "peticion_1 call failed");
        free(pet);
        pthread_exit((void *)(intptr_t)resp);
    }
    clnt_destroy(clnt);

    free(pet);
    pthread_exit((void *)(intptr_t)resp);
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
        //printf("Error en la creación del socket");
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
        //printf("Error en la asignación de la dirección del servidor");
        return (-1);
    }

    // Escuchar conexiones entrantes
    ret = listen(sd, SOMAXCONN);
    if (ret == -1) {
        //printf("Error en listen\n");
        return -1;
    }

    printf("s> init server %s:%s\n", inet_ntoa(server_addr.sin_addr), argv[1]);

    // Inicializar mutex y atributos de hilos
    pthread_attr_t attr;
    pthread_t thid;
    pthread_mutex_init(&pet_mutex, NULL);
    pthread_cond_init(&pet_copiada, NULL);
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    while (1) {
        // Bucle infinito para recibir petes   
        struct sockaddr_in client_addr;
        socklen_t size = sizeof(client_addr);
        

        // Aceptar conexión entrante
        int sc = accept(sd, (struct sockaddr *)&client_addr, (socklen_t *)&size);
        if (sc == -1) {
            //printf("Error en accept\n");
            return -1;
        }

        struct hilo_args args;
        args.client_addr = client_addr;
        args.sc = sc;

        // Crear un hilo para tratar la petición
        if (pthread_create(&thid, &attr, hilo_tratarpet, &args) == 0) {
            pthread_mutex_lock(&pet_mutex);
            while (mensaje_copiado == 0) {
                pthread_cond_wait(&pet_copiada, &pet_mutex);
            }
            mensaje_copiado = 0;
            pthread_mutex_unlock(&pet_mutex);
        } else {
            perror("Error al crear el hilo");
            return -2;
        }

        pthread_detach(thid); // Desvincular el hilo para limpieza automática
    }

    return 0;
}