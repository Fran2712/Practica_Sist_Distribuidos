#include "servicio.h"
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


const char *carpeta_raiz = "./service"; // Nombre del almacen
const char *carpeta_users = "./service/users"; // Carpeta donde se guardan los usuarios
const char *carpeta_files = "./service/files"; // Carpeta donde se guardan los archivos


// FUNCIONES DE APOYO
int existeService() {
    DIR *dir = opendir(carpeta_raiz);

    if (dir != NULL) {
        // existe la carpeta
        closedir(dir);
        return 1;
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
        perror("Error al abrir la carpeta");
        return -1;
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
            perror("Error al obtener la información del archivo");
            continue;
        }

        if (S_ISDIR(info.st_mode)) {
            // Es un subdirectorio, llamar recursivamente
            borrarCarpeta(ruta_completa);
        } else {
            // Es un archivo, eliminarlo
            if (remove(ruta_completa) != 0) {
                perror("Error al eliminar archivo");
            }
        }
    }
    closedir(dir);
    // Borrar la carpeta vacía
    if (rmdir(ruta) != 0) {
        perror("Error al eliminar la carpeta");
        return -1;
    }
    return 0;
}


// IMPLEMENTACIONES DE LAS FUNCIONES DE SERVICIO.h

int registerClient(char *username){
    printf("cliente registrado: %s\n", username);
    return '0';
}

