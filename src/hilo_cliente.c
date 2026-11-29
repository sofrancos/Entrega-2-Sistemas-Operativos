/*
  Un hilo POSIX por cliente: bucle de atención y manejo de los tres tipos de desconexión.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netdb.h>

#include "hilo_cliente.h"
#include "protocolo.h"
#include "busqueda.h"

/* Argumentos del hilo: se reservan con malloc en lanzar_hilo_cliente()
 * y se liberan dentro del hilo. */
typedef struct {
    int  fd;
    char ruta_csv[256];
} args_hilo_t;

/* Escribe IP:puerto del cliente (solo para los mensajes de log). */
static void describir_cliente(int fd, char *out, size_t tam)
{
    struct sockaddr_storage addr;
    socklen_t len = sizeof addr;
    char host[64], serv[16];

    if (getpeername(fd, (struct sockaddr *)&addr, &len) == 0 &&
        getnameinfo((struct sockaddr *)&addr, len, host, sizeof host,
                    serv, sizeof serv, NI_NUMERICHOST | NI_NUMERICSERV) == 0)
        snprintf(out, tam, "%s:%s", host, serv);
    else
        snprintf(out, tam, "desconocido");
}

/* Envía una respuesta sencilla (FIN o ERROR). Retorna 0 o -1. */
static int responder(int fd, int tipo, const char *texto)
{
    respuesta_t r;
    memset(&r, 0, sizeof r);
    r.tipo = tipo;
    if (texto != NULL)
        snprintf(r.registro, sizeof r.registro, "%s", texto);
    return enviar_respuesta(fd, &r);
}

static void *atender_cliente(void *arg)
{
    args_hilo_t *a = arg;
    int fd = a->fd;
    char ruta[sizeof a->ruta_csv];
    char quien[96];
    unsigned long id = (unsigned long)pthread_self();

    snprintf(ruta, sizeof ruta, "%s", a->ruta_csv);
    free(a);                       /* ya copiamos lo que necesitamos */

    describir_cliente(fd, quien, sizeof quien);
    fprintf(stderr, "[hilo %lx] cliente conectado: %s\n", id, quien);

    solicitud_t sol;
    for (;;) {
        errno = 0;
        int r = recibir_solicitud(fd, &sol);

        if (r == 0) {
            /* Desconexión remota: recv() devolvió 0 sin MSG_SALIR previo */
            fprintf(stderr, "[hilo %lx] %s cerró la conexión (recv()==0)\n", id, quien);
            break;
        }
        if (r == -1) {
            /* Desconexión inesperada: RST, red caída, mensaje a medias */
            fprintf(stderr, "[hilo %lx] %s error de comunicación: %s\n", id, quien,
                    errno != 0 ? strerror(errno) : "mensaje incompleto");
            break;
        }

        if (sol.tipo == MSG_SALIR) {
            /* Desconexión normal: se confirma con RESP_FIN y se termina */
            if (responder(fd, RESP_FIN, NULL) == -1)
                fprintf(stderr, "[hilo %lx] no se pudo confirmar la salida\n", id);
            fprintf(stderr, "[hilo %lx] %s salió con MSG_SALIR\n", id, quien);
            break;
        }

        if (sol.tipo == MSG_CONSULTA) {
            if (buscar_y_responder(fd, ruta, &sol) == -1) {
                fprintf(stderr, "[hilo %lx] falló el envío a %s; se cierra\n", id, quien);
                break;
            }
            continue;
        }

        /* Tipo que no existe en el protocolo: se avisa y se sigue */
        if (responder(fd, RESP_ERROR, "tipo de solicitud desconocido") == -1)
            break;
    }

    if (close(fd) == -1)
        perror("close(fd_cliente)");
    fprintf(stderr, "[hilo %lx] hilo terminado\n", id);
    return NULL;
}

int lanzar_hilo_cliente(int fd_cliente, const char *ruta_csv)
{
    args_hilo_t *a = malloc(sizeof *a);
    if (a == NULL) {
        perror("malloc");
        return -1;
    }
    a->fd = fd_cliente;
    snprintf(a->ruta_csv, sizeof a->ruta_csv, "%s", ruta_csv);

    pthread_t tid;
    int rc = pthread_create(&tid, NULL, atender_cliente, a);
    if (rc != 0) {                 /* pthread_create devuelve el código, no usa errno */
        fprintf(stderr, "pthread_create: %s\n", strerror(rc));
        free(a);                   /* el hilo no existe, nadie más lo liberará */
        return -1;
    }

    rc = pthread_detach(tid);      /* al terminar, el sistema libera sus recursos solo */
    if (rc != 0)
        fprintf(stderr, "pthread_detach: %s\n", strerror(rc));
    return 0;
}