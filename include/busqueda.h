#ifndef BUSQUEDA_H
#define BUSQUEDA_H

#include "protocolo.h"

/*
 * Recorre el CSV secuencialmente en disco y envía al cliente (fd) hasta
 * MAX_RESULTADOS mensajes RESP_REGISTRO seguidos de RESP_FIN, o bien
 * RESP_SIN_RESULTADOS / RESP_ERROR.
 *
 * Retorna 0 si se enviaron las respuestas, -1 si falló la comunicación.
 */
int buscar_y_responder(int fd, const char *ruta_csv, const solicitud_t *sol);

#endif