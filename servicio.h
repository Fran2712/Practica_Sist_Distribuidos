#ifndef SERVICIO_H
#define SERVICIO_H

// Estructura de ficheros:
//  ./service
//      ./users/
//          ./username1
//              ./address.txt (ip:port)
//          ./username2
//              ./address.txt (ip:port)
//      ./files/
//          ./username1
//              ./filelist.txt (filename:description)
//          ./username2
//              ./filelist.txt (filename:description)

/**
 * @brief Este servicio registra un cliente en el sistema.
 * 
 * 
 * @param username nombre de usuario.
 * @return int El servicio devuelve un byte que codifica el resultado de la operacion.
 * @retval 0 si se insertó con éxito.
 * @retval 1 si el usuario ya esta registrado previamente.
 * @retval 2  en cualquier otro caso.
 */
int registerClient(char *username);

/**
 * @brief Este servicio elimina a un cliente registrado del el sistema.
 * 
 * 
 * @param username nombre de usuario.
 * @return int El servicio devuelve un byte que codifica el resultado de la operacion.
 * @retval 0 si se borro con éxito.
 * @retval 1 si el usuario no existe.
 * @retval 2  en cualquier otro caso.
 */
int unregisterClient(char *username);

/**
 * @brief Este servicio conecta a un cliente registrado del el sistema.
 * 
 * 
 * @param username nombre de usuario.
 * @param puerto puerto donde escucha el cliente.
 * @param ip ip donde escucha el cliente.
 * @return int El servicio devuelve un byte que codifica el resultado de la operacion.
 * @retval 0 si se conecto con éxito.
 * @retval 1 si el usuario no existe.
 * @retval 2 usuario ya conectado.
 * @retval 3 cualquier otro error.
 */
int connectClient(char *username, int puerto, char *ip);

/**
 * @brief Este servicio desconecta a un cliente registrado del el sistema.
 * 
 * 
 * @param username nombre de usuario.
 * @return int El servicio devuelve un byte que codifica el resultado de la operacion.
 * @retval 0 si se desconecto con éxito.
 * @retval 1 si el usuario no existe.
 * @retval 2 si no está conectado.
 * @retval 3 cualquier otro error.
 */
int disconnectClient(char *username);

/**
 * @brief Este servicio publica un archivo en el sistema.
 * 
 * 
 * @param username nombre de usuario.
 * @param filename nombre del archivo (rita absoluta del archivo).
 * @param description descripcion del archivo.
 * @return int El servicio devuelve un byte que codifica el resultado de la operacion.
 * @retval 0 publicado con éxito.
 * @retval 1 si el usuario no existe.
 * @retval 2 si no está conectado.
 * @retval 3 fichero ya publicado.
 * @retval 4 cualquier otro error.
 */
int publishFile(char *username, char* filename, char* description); 

/**
 * @brief Este servicio elimina un archivo publicado en el sistema.
 * 
 * 
 * @param username nombre de usuario.
 * @param filename nombre del archivo (rita absoluta del archivo).
 * @return int El servicio devuelve un byte que codifica el resultado de la operacion.
 * @retval 0 borrado con éxito.
 * @retval 1 si el usuario no existe.
 * @retval 2 si no está conectado.
 * @retval 3 fichero no ha sido publicado.
 * @retval 4 cualquier otro error.
 */
int deleteFile(char *username, char* filename); 


// Estructura para almacenar la información del cliente
struct client_info {
    char username[256]; // Nombre de usuario
    char ip[16]; // IP del cliente
    int puerto; // Puerto del cliente
};


/**
 * @brief Este servicio muestra usuarios conectados en el sistema
 * 
 * @param username nombre de usuario.
 * @param clientes Lista de client_info donde se insertarán los usuarios conectados.
 * @param num_clientes Puntero a un entero que almacena el número de clientes conectados.
 * @return int El servicio devuelve un byte que codifica el resultado de la operacion.
 * @retval 0 listado recuperado con éxito.
 * @retval 1 si el usuario no existe.
 * @retval 2 si no está conectado.
 * @retval 3 cualquier otro error.
 */
int listUsers(char* username, struct client_info **clientes, int *num_cliente); 




/**
 * @brief Este servicio muestra usuarios conectados en el sistema
 * 
 * @param username nombre de usuario de quien solicita la lista.
 * @param username_a_buscar nombre de usuario a buscar.
 * @param filelist Lista de archivos donde se insertarán los archivos publicados.
 * @param num_files Puntero a un entero que almacena el número de archivos publicados.
 * @return int El servicio devuelve un byte que codifica el resultado de la operacion.
 * @retval 0 listado recuperado con éxito.
 * @retval 1 si el usuario que realiza la accion no existe.
 * @retval 2 si el usuario que realiza la accion no está conectado.
 * @retval 3 usuario a buscar no existe.
 * @retval 4 cualquier otro error.
 */
int listContent(char *username, char* username_a_buscar, char***filelist, int *num_files); 


#endif