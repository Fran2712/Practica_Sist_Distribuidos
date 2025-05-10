#include "almacen.h"
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <pthread.h>
#include <stdlib.h>


// Mutex para proteger el acceso a recursos compartidos
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER; 


#define CARPETA_RAIZ "./service" // Nombre del almacen
#define CARPETA_USERS "./service/users/" // Carpeta donde se guardan los usuarios
#define CARPETA_FILES "./service/files/"// Carpeta donde se guardan los archivos
#define USERS_TXT "/address.txt" // Nombre del archivo donde se guardan datos de usuarios ./service/users/user1/address.txt
#define USER_FILES_TXT "/filelist.txt" // Nombre del archivo donde se guardan los archivos de un usuario ./service/files/user1/filelist.txt


// FUNCIONES DE APOYO

/**
 * @brief Verifica si existe una carpeta, si no existe la crea
 * 
 * @param ruta ruta de la carpeta
 * @return int 
 */
int existeCarpeta(char *carpeta) {
    DIR *dir = opendir(carpeta);
    if (dir == NULL) {
        // NO existe la carpeta
        if (mkdir(carpeta, 0777) != 0) {
            // printf("Error al crear el directorio: %s\n", carpeta_raiz);
            closedir(dir);
            return -1;
        }
    }
    closedir(dir);
    return 0;
}

/**
 * @brief Elimina una carpeta y todo su contenido
 * 
 * @param ruta ruta de la carpeta a borrar
 * @return int 
 */
int borrarCarpeta(const char *ruta) {
    DIR *dir = opendir(ruta);
    struct dirent *ent; // Puntero para leer los archivos de la carpeta

    if (dir == NULL) {
        // No existe la carpeta
        //perror("Error al abrir la carpeta");
        return 1;
    }

    while ((ent = readdir(dir)) != NULL) {
        // Ignorar las entradas "." y ".."
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }

        // Crear la ruta completa
        char ruta_completa[1024];
        snprintf(ruta_completa, sizeof(ruta_completa), "%s/%s", ruta, ent->d_name);

        struct stat info;
        if (stat(ruta_completa, &info) == -1) { // Obtener información del archivo
            //perror("Error al obtener la información del archivo");
            continue;
        }

        if (S_ISDIR(info.st_mode)) {
            // Es un subdirectorio, llamar recursivamente
            borrarCarpeta(ruta_completa);
        } else {
            // Es un archivo, eliminarlo
            if (remove(ruta_completa) != 0) {
                //perror("Error al eliminar archivo");
                return 2;
            }
        }
    }
    closedir(dir);
    // Borrar la carpeta vacía
    if (rmdir(ruta) != 0) {
        //perror("Error al eliminar la carpeta");
        return 2; 
    }
    return 0;
}

/**
 * @brief Funcion que verifica si el usuario existe y si está conectado
 * 
 * @param username 
 * @return int 
 * @retval 0 usuario existe y conectado
 * @retval 1 usuario no existe
 * @retval 2 usuario no conectado
 * @retval 4 error al asignar memoria
 */
int userExist(char* username){
    // Verificar si el usuario existe y si está conectado
    int tamano_ruta =  strlen(CARPETA_USERS) + strlen(username) + strlen(USERS_TXT) + 1; //  \0
    char *ruta = malloc(tamano_ruta);
    if (ruta == NULL) {
        return 4; // Error al asignar memoria
    }
    strcpy(ruta, CARPETA_USERS);// ./service/users/
    strcat(ruta, username); // ./service/users/username

    strcat(ruta, USERS_TXT); // ./service/users/username/address.txt
    FILE* file_ptr;
    file_ptr = fopen(ruta, "r");
    if (file_ptr == NULL) {
        free(ruta);
        return 1; // usuario no existe
    }
    fseek(file_ptr, 0, SEEK_END); // mover al final
    long size = ftell(file_ptr);  // obtener tamaño
    if (size == 0) {
        // archino vacio
        fclose(file_ptr);
        free(ruta);
        return 2; // Usuario no conectado
    }
    fclose(file_ptr);
    free(ruta);
    return 0; // usuario existe y conectado
}

/**
 * @brief Funcion que elimina un archivo de la lista de archivos
 * 
 * @param filename archivo a eliminar
 * @param filelist_path ruta del archivo donde se encuentra la lista de archivos
 * @return int 
 * @retval 0 archivo eliminado
 * @retval 4 cualquier otro error
 * 
 */
int remove_file_from_list(const char *filename, const char *filelist_path) {
    FILE *file_ptr = fopen(filelist_path, "r");
    if (!file_ptr) {
        perror("Error al abrir el archivo original");
        return 4;
    }

    FILE *temp_file = fopen("temp_filelist.txt", "w");
    if (!temp_file) {
        perror("Error al abrir el archivo temporal");
        fclose(file_ptr);
        return 4;
    }
    int response = 3; // Por defecto, no se encuentra el archivo

    char buffer[512];
    while (fgets(buffer, sizeof(buffer), file_ptr)) {
        // Buscar ':' en la línea
        char *colon_pos = strchr(buffer, ':');
        if (colon_pos) {
            *colon_pos = '\0'; // Terminar la cadena en ':' → obtenemos solo el nombre de archivo
            if (strcmp(buffer, filename) == 0) {
                // Coincide → omitir la línea (no escribirla)
                response = 0;
            }else{
                *colon_pos = ':'; // Restaurar línea si no hay coincidencia
                fputs(buffer, temp_file); // Copiar línea al temporal
            }
            
        }
        
    }
    

    fclose(file_ptr);
    fclose(temp_file);

    // Reemplazar archivo original con el temporal
    remove(filelist_path);
    rename("temp_filelist.txt", filelist_path);
    return response;
}


// IMPLEMENTACIONES DE LAS FUNCIONES DE SERVICIO.h

int registerClient(char *username){
    pthread_mutex_lock(&mutex); 
    // Verificar si el almacenamiento esta creado
    // Tanto la carpeta raiz como la de los usuarios
    int res_existe;
    res_existe = existeCarpeta(CARPETA_RAIZ);
    if (res_existe != 0) {
        // printf("Error al crear el directorio: %s\n", carpeta_raiz);
        pthread_mutex_unlock(&mutex);
        return -1;
    }
    res_existe = existeCarpeta(CARPETA_USERS);
    if (res_existe != 0) {
        // printf("Error al crear el directorio: %s\n", carpeta_raiz);
        pthread_mutex_unlock(&mutex);
        return -1;
    }
    // Aqui está creada ./service y ./service/users
    // Crear la carpeta del usuario ./service/users/username
    int tamano_ruta =  strlen(CARPETA_USERS) + strlen(username) + strlen(USERS_TXT) + 1; //  \0
    char *ruta = malloc(tamano_ruta);
    strcpy(ruta, CARPETA_USERS);// ./service/users/
    strcat(ruta, username); // ./service/users/username

    DIR *dir;
    dir = opendir(ruta);
    // Crea el directorio con el nombre de la clave, si falla devuelve -1
    if (mkdir(ruta,0777) != 0) {
        // Carpeta ya existe
        closedir(dir);
        free(ruta);
        pthread_mutex_unlock(&mutex);
        return 1; // Ya esta registrado previamente
    }
    closedir(dir);
    strcat(ruta, USERS_TXT); // ./service/users/username/address.txt
    // Crear el archivo ./service/users/username/address.txt
    FILE* file_ptr;
    file_ptr = fopen(ruta, "w");
    if (file_ptr == NULL) {
        fclose(file_ptr);
        free(ruta);
        pthread_mutex_unlock(&mutex);
        return 2; // Error al crear el archivo
    }
    free(ruta);
    pthread_mutex_unlock(&mutex);
    return 0;
}
int unregisterClient(char *username){
    pthread_mutex_lock(&mutex); 
    // Crear la carpeta del usuario ./service/users/username
    int tamano_ruta =  strlen(CARPETA_USERS) + strlen(username) + strlen(USERS_TXT) + 1; //  \0
    char *ruta = malloc(tamano_ruta);
    if (ruta == NULL) {
        pthread_mutex_unlock(&mutex);
        return 3; // Error al asignar memoria
    }
    strcpy(ruta, CARPETA_USERS);// ./service/users/
    strcat(ruta, username); // ./service/users/username
    int res_borrar;
    res_borrar = borrarCarpeta(ruta); 
    free(ruta);
    pthread_mutex_unlock(&mutex);
    return res_borrar;
}

int connectClient(char *username, int puerto, char *ip){
    pthread_mutex_lock(&mutex); 
    // Crear la carpeta del usuario ./service/users/username
    int tamano_ruta =  strlen(CARPETA_USERS) + strlen(username) + strlen(USERS_TXT) + 1; //  \0
    char *ruta = malloc(tamano_ruta);
    if (ruta == NULL) {
        pthread_mutex_unlock(&mutex);
        return 3; // Error al asignar memoria
    }
    strcpy(ruta, CARPETA_USERS);// ./service/users/
    strcat(ruta, username); // ./service/users/username
    strcat(ruta, USERS_TXT); // ./service/users/username/address.txt
    FILE* file_ptr;
    file_ptr = fopen(ruta, "r");
    if (file_ptr == NULL) {
        free(ruta);
        pthread_mutex_unlock(&mutex);
        return 1; // usuario no existe
    }
    fseek(file_ptr, 0, SEEK_END); // mover al final
    long size = ftell(file_ptr);  // obtener tamaño
    if (size > 0) {
        // archino no vacio
        fclose(file_ptr);
        free(ruta);
        pthread_mutex_unlock(&mutex);
        return 2; // Usuario ya conectado
        
    }
    fclose(file_ptr);
    file_ptr = fopen(ruta, "w");
    fprintf(file_ptr, "%s:%d\n", ip, puerto);
    fclose(file_ptr);
    free(ruta);
    pthread_mutex_unlock(&mutex);
    return 0;
}

int disconnectClient(char *username){
    pthread_mutex_lock(&mutex); 
    // Crear la carpeta del usuario ./service/users/username
    int tamano_ruta =  strlen(CARPETA_USERS) + strlen(username) + strlen(USERS_TXT) + 1; //  \0
    char *ruta = malloc(tamano_ruta);
    if (ruta == NULL) {
        pthread_mutex_unlock(&mutex);
        return 3; // Error al asignar memoria
    }
    strcpy(ruta, CARPETA_USERS);// ./service/users/
    strcat(ruta, username); // ./service/users/username
    strcat(ruta, USERS_TXT); // ./service/users/username/address.txt
    FILE* file_ptr;
    file_ptr = fopen(ruta, "r");
    if (file_ptr == NULL) {
        free(ruta);
        pthread_mutex_unlock(&mutex);
        return 1; // usuario no existe
    }
    fseek(file_ptr, 0, SEEK_END); // mover al final
    long size = ftell(file_ptr);  // obtener tamaño
    if (size == 0) {
        // archino vacio
        fclose(file_ptr);
        free(ruta);
        pthread_mutex_unlock(&mutex);
        return 2; // Usuario no conectado
        
    }

    fclose(file_ptr);
    file_ptr = fopen(ruta, "w");
    fclose(file_ptr);
    free(ruta);

    pthread_mutex_unlock(&mutex);
    return 0;
}

int publishFile(char *username, char *filename, char *description){
    pthread_mutex_lock(&mutex); 
    int res_existe;
    res_existe = existeCarpeta(CARPETA_RAIZ);
    if (res_existe != 0) {
        // printf("Error al crear el directorio: %s\n", carpeta_raiz);
        pthread_mutex_unlock(&mutex);
        return 4;
    }
    res_existe = existeCarpeta(CARPETA_USERS);
    if (res_existe != 0) {
        // printf("Error al crear el directorio: %s\n", carpeta_raiz);
        pthread_mutex_unlock(&mutex);
        return 4;
    }
    int tamano_ruta;
    char* ruta;
    FILE* file_ptr;

    // Verificar si el usuario existe y si está conectado
    res_existe = userExist(username);
    if (res_existe != 0) {
        // printf("Error al crear el directorio: %s\n", carpeta_raiz);
        pthread_mutex_unlock(&mutex);
        return res_existe; // usuario no existe o no conectado
    }

    // Crear la carpeta del usuario ./service/files/username/filelist.txt
    res_existe = existeCarpeta(CARPETA_FILES);
    if (res_existe != 0) {
        // printf("Error al crear el directorio: %s\n", carpeta_raiz);
        pthread_mutex_unlock(&mutex);
        return 4;
    }


    tamano_ruta =  strlen(CARPETA_FILES) + strlen(username) + strlen(USER_FILES_TXT) + 1; //  \0
    ruta = malloc(tamano_ruta);

    strcpy(ruta, CARPETA_FILES);// ./service/files/
    strcat(ruta, username); // ./service/files//username
    res_existe = existeCarpeta(ruta);
    if (res_existe != 0) {
        // printf("Error al crear el directorio: %s\n", carpeta_raiz);
        free(ruta);
        pthread_mutex_unlock(&mutex);
        return 4;
    }
    strcat(ruta, USER_FILES_TXT); // ./service/files/username/filelist.txt
    // Ver si existe el archivo y si tiene contenido
    file_ptr = fopen(ruta, "r");
    if (file_ptr == NULL) {
        // archivo no existe 
        file_ptr = fopen(ruta, "w");
        if (file_ptr == NULL) {
            free(ruta);
            pthread_mutex_unlock(&mutex);
            return 4; // Error al crear el archivo
        }
        // escribir el puerto y la ip
        fprintf(file_ptr, "%s:%s\n", filename, description);
        fclose(file_ptr);
    } else {
        // archivo existe
        // Verificar si el archivo ya está en la lista
        char line[512];
        while (fgets(line, sizeof(line), file_ptr)) {
            char *colon_pos = strchr(line, ':');
            if (colon_pos) {
            *colon_pos = '\0'; // Terminar la cadena en ':'
            if (strcmp(line, filename) == 0) {
                // Archivo ya existe en la lista
                fclose(file_ptr);
                free(ruta);
                pthread_mutex_unlock(&mutex);
                return 3; // Archivo ya publicado
            }
            }
        }
        rewind(file_ptr); // Volver al inicio del archivo
        fseek(file_ptr, 0, SEEK_END); // mover al final
        long size = ftell(file_ptr);  // obtener tamaño
        if (size == 0) {
            // archivo vacio
            fclose(file_ptr);
            file_ptr = fopen(ruta, "w"); // modo escritura, si no existe lo crea
            fprintf(file_ptr, "%s:%s\n", filename, description);
            pthread_mutex_unlock(&mutex);
            fclose(file_ptr);
        } else {
            fclose(file_ptr);
            file_ptr = fopen(ruta, "a"); // modo append, añade al final
            if (file_ptr == NULL) {
                free(ruta);
                pthread_mutex_unlock(&mutex);
                return 4; // Error al abrir el archivo
            }
            fprintf(file_ptr, "%s:%s\n", filename, description);
            fclose(file_ptr);
        } 
    }

    free(ruta);
    pthread_mutex_unlock(&mutex);
    return 0; // TODO: REVISAR RETUNRS
}



int deleteFile(char *username, char *filename){
    pthread_mutex_lock(&mutex); 

    int res_existe;
    int tamano_ruta;
    char* ruta;
    FILE* file_ptr;
    res_existe = userExist(username);
    if (res_existe != 0) {
        // printf("Error al crear el directorio: %s\n", carpeta_raiz);
        pthread_mutex_unlock(&mutex);
        return res_existe; // usuario no existe o no conectado
    }
    // Verificar la si tiene archivos en filelist.txt
    tamano_ruta =  strlen(CARPETA_FILES) + strlen(username) + strlen(USER_FILES_TXT) + 1; //  \0
    ruta = malloc(tamano_ruta);

    strcpy(ruta, CARPETA_FILES);// ./service/files/
    strcat(ruta, username); // ./service/files//username
    strcat(ruta, USER_FILES_TXT); // ./service/files/username/filelist.txt
    file_ptr = fopen(ruta, "r");
    if (file_ptr == NULL) {
        // archivo no existe 
        free(ruta);
        pthread_mutex_unlock(&mutex);
        return 3; // ??
    }
    fclose(file_ptr);
    res_existe= remove_file_from_list(filename,ruta);
    
    pthread_mutex_unlock(&mutex);    
    return res_existe; // TODO: REVISAR RETUNRS
}

int listUsers(char* username, struct client_info **clientes, int *num_clientes){
    pthread_mutex_lock(&mutex); 
    int res_existe;
    res_existe = userExist(username);
    if (res_existe != 0) {
        // printf("Error al crear el directorio: %s\n", carpeta_raiz);
        pthread_mutex_unlock(&mutex);
        switch (res_existe){
            case 4:
                return 3;
                break;
            
            default:
                return res_existe; // usuario no existe o no conectado
                break;
        }
        
    }
    // Buscar en la carpeta de usuarios
    // Verificar está asignada una ip y un puerto en el archivo address.txt
    DIR *dir = opendir(CARPETA_USERS);
    if (dir == NULL) {
        pthread_mutex_unlock(&mutex);
        return 3;
    }

    struct dirent *ent;
    *clientes = NULL;
    *num_clientes = 0;
    // Iterar sobre los archivos en la carpeta de usuarios
    // Ignorar las entradas "." y ".."
    while ((ent = readdir(dir)) != NULL) {
        if (strcmp(ent->d_name, ".") != 0 && strcmp(ent->d_name, "..") != 0) {
            int tamano_ruta = strlen(CARPETA_USERS) + strlen(ent->d_name) + strlen(USERS_TXT) + 1;
            char *ruta = malloc(tamano_ruta);
            if (!ruta) continue;

            strcpy(ruta, CARPETA_USERS); // ./service/users/
            strcat(ruta, ent->d_name); // ./service/users/username
            strcat(ruta, USERS_TXT);   // ./service/users/username/address.txt
            // Verificar si el archivo existe y tiene contenido
            FILE* file_ptr = fopen(ruta, "r");
            if (!file_ptr) {
                free(ruta); // Archivo no existe 
                continue;
            }
            // Comprobar si el archivo tiene contenido
            fseek(file_ptr, 0, SEEK_END);
            long size = ftell(file_ptr);
            if (size == 0) {
                fclose(file_ptr); // Archivo vacío -> no está conectado
                free(ruta);
                continue;
            }
            // archivo no esta vacio, esta conectado
            // Volver al inicio del archivo para leer la IP y el puerto
            rewind(file_ptr); 
            char buffer[512];
            // Leer la IP y el puerto y guardarlo en el  buffer
            if (fgets(buffer, sizeof(buffer), file_ptr) == NULL) {
                fclose(file_ptr);
                free(ruta);
                continue;
            }
            // Liberamos la memoria del puntero
            fclose(file_ptr);
            free(ruta);

            struct client_info info;
            char *token = strtok(buffer, ":");
            // Como la dirección IP y el puerto están separados por ':', usamos strtok para separarlos
            // ip:puerto
            if (token) {
                // guardamos la ip en el campo de la estructura
                strncpy(info.ip, token, sizeof(info.ip) - 1);
                info.ip[sizeof(info.ip) - 1] = '\0'; // Aseguramos que la cadena esté terminada
                // Obtenemos el puerto
                token = strtok(NULL, ":\n");
                if (token) {
                    info.puerto = atoi(token); // Convertimos el puerto a entero y lo guardamos en la estructura
                } else continue;
            } else continue;
            // Guardamos el nombre de usuario (nombre de la carpeta)
            strncpy(info.username, ent->d_name, sizeof(info.username) - 1);
            info.username[sizeof(info.username) - 1] = '\0';
            // Añadir la información del cliente a la lista
            // Reasignar memoria para la lista de clientes
            struct client_info *temp = realloc(*clientes, (*num_clientes + 1) * sizeof(struct client_info));
            if (!temp) continue;  // No aumentar si falla
            *clientes = temp;
            (*clientes)[*num_clientes] = info; // Guardar la información del cliente en la lista
            (*num_clientes)++;
        }
    }

    closedir(dir);
    pthread_mutex_unlock(&mutex);
    return 0;
}

int listContent(char *username, char* username_a_buscar, char***filelist, int *num_files){
    pthread_mutex_lock(&mutex); 

    int res_existe;
    res_existe = userExist(username);
    if (res_existe != 0) {
        // printf("Error al crear el directorio: %s\n", carpeta_raiz);
        pthread_mutex_unlock(&mutex);
        return res_existe; // usuario no existe o no conectado  
    }
     // Verificar la si tiene archivos en filelist.txt
    int tamano_ruta =  strlen(CARPETA_FILES) + strlen(username_a_buscar) + strlen(USER_FILES_TXT) + 1; //  \0
    char *ruta = malloc(tamano_ruta);
    FILE* file_ptr;
    strcpy(ruta, CARPETA_FILES);// ./service/files/
    strcat(ruta, username_a_buscar); // ./service/files//username
    strcat(ruta, USER_FILES_TXT); // ./service/files/username/filelist.txt
    file_ptr = fopen(ruta, "r");
    if (file_ptr == NULL) {
        // archivo no existe 
        free(ruta);
        pthread_mutex_unlock(&mutex);
        return 3; // ??
    }

    // Contar el número de líneas en el archivo
    *num_files = 0;
    char c;
    while ((c = fgetc(file_ptr)) != EOF) {
        if (c == '\n') {
            *num_files = *num_files + 1;
        }
    }
    rewind(file_ptr); // Vuelve al inicio del archivo
    
    *filelist = malloc(*num_files * sizeof(char*));
    // Obtener la lista de archivos
    for (int i = 0; i < *num_files; i++) {
        (*filelist)[i] = NULL; // Por seguridad
    }
    // Leer el archivo y almacenar los nombres de los archivos en la lista
    // Los archivos están separados por ':'
    // nomrbe:descripcion
    int i = 0;
    char buffer[512];
    while (fgets(buffer, sizeof(buffer), file_ptr)) {
        char *colon_pos = strchr(buffer, ':');
        if (colon_pos) {
            *colon_pos = '\0';  // Termina la cadena en ':'
        } else {
            buffer[strcspn(buffer, "\n")] = '\0';  // Quita salto de línea
        }

        // Reservar memoria y copiar la línea
        (*filelist)[i] = malloc(strlen(buffer) + 1);
        if ((*filelist)[i] == NULL) {
            fclose(file_ptr);
            free(ruta);
            pthread_mutex_unlock(&mutex);
            return 4;
        }
        strcpy((*filelist)[i], buffer); // Copiar el nombre del archivo en la lista
        i++;
    }


    fclose(file_ptr);
    free(ruta);
    pthread_mutex_unlock(&mutex);
    return 0; // TODO: REVISAR RETUNRS
}
