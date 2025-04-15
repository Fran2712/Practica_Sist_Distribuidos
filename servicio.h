#ifndef SERVICIO_H
#define SERVICIO_H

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



#endif