/*
 * protocolo.h — Definiciones compartidas entre cliente y servidor.
 *
 * Aquí irá el protocolo acordado por el grupo: tipos de mensaje
 * (consulta, respuesta, sin resultados, terminación), formato de los
 * parámetros y cómo se delimitan los mensajes, teniendo en cuenta que
 * TCP es un flujo de bytes (un send() no equivale a un recv()).
*/
 
#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#define PUERTO_DEFECTO 3535
#define BACKLOG 8

/* Ruta del CSV si el servidor no recibe otra como argumento */
#define RUTA_CSV_DEFECTO "data/cats_dataset.csv"




#include <stddef.h>   /* size_t */
#include <string.h>

/* Envía exactamente n bytes.*/


/* Tamaños máximos */
#define TAM_VALORUSUARIO 128    /* texto que escribe el usuario */
#define TAM_REGISTRO     1024   /* un registro del CSV          */
#define MAX_RESULTADOS   30     /* resultados por consulta que el programa muestra, RESP_FIN dice cuántos hubo en total */

/* Tipos de solicitud */
#define MSG_CONSULTA 1
#define MSG_SALIR   2

/* Criterios de búsqueda, idealmente se van a convertir y a buscar como flotantes*/
#define CRITERIO_RAZA   1
#define CRITERIO_EDAD  2
#define CRITERIO_PESO     3
#define CRITERIO_COLOR     4
#define CRITERIO_GENERO 5



/* Tipos de respuesta */
#define RESP_REGISTRO       1   /* trae un registro               */
#define RESP_FIN            2   /* no hay más registros           */
#define RESP_SIN_RESULTADOS 3   /* la búsqueda no encontró nada   */
#define RESP_ERROR          4   /* algo falló en el servidor      */


/*
 * Regla para los camposde texto para que no se vayan a leer arreglos fuera de memoria.
 Después de 127 bytes no se puede seguir leyendo
 *   - Quien envía garantiza que terminan en '\0' (usar snprintf o strncpy
 *     dejando el último byte en '\0').
 *   - Quien recibe no confía en eso: recibir_solicitud() y recibir_respuesta()
 *     fuerzan el '\0' en la última posición del arreglo.
 */

/* Mensaje cliente -> servidor */
typedef struct {
    int  tipo;                      /* MSG_CONSULTA o MSG_SALIR */
    int  criterio;                  /* CRITERIO_...             */
    char valor[TAM_VALORUSUARIO];   /* lo que se busca          */
} solicitud_t;

/* Mensaje servidor -> cliente */
typedef struct {
    int  tipo;                    /* RESP_...                                     */
    int  total;                   /* en RESP_FIN: coincidencias totales del CSV   */
    char registro[TAM_REGISTRO];  /* registro o mensaje de error                  */
} respuesta_t;

 /* Retorna 0 si se envió todo, -1 si hubo error. */
int enviar_todo(int fd, const void *buf, size_t n);

/* Recibe exactamente n bytes.
 * Retorna 1 si llegó completo, 0 si el otro extremo cerró la conexión,
 * -1 si hubo error. */
int recibir_todo(int fd, void *buf, size_t n);

/* atajos para lo demás*/
int enviar_solicitud(int fd, const solicitud_t *s);
int recibir_solicitud(int fd, solicitud_t *s);
int enviar_respuesta(int fd, const respuesta_t *r);
int recibir_respuesta(int fd, respuesta_t *r);

#endif /* PROTOCOLO_H */
