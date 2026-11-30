#ifndef HILO_CLIENTE_H
#define HILO_CLIENTE_H

/*
 * Crea un hilo (detached) que atiende al cliente conectado en fd_cliente.
 *
 * Retorna 0 si el hilo quedó creado. El hilo es dueño de fd_cliente y
 * lo cierra al terminar.
 * Retorna -1 si no se pudo crear el hilo. fd_cliente NO se cerró: quien
 * llamó (el accept() del hilo principal) debe cerrarlo.
 */
int lanzar_hilo_cliente(int fd_cliente, const char *ruta_csv);

#endif

