/*
 *Se busca repetir las funciones de send y rcv hasta completar el total de bytes que se transfieren en la estructura
 */
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>

#include "protocolo.h"

int enviar_todo(int fd, const void *buf, size_t n)
{
    const char *p = buf;
    size_t enviados = 0;

    while (enviados < n) {

        ssize_t r = send(fd, p + enviados, n - enviados, MSG_NOSIGNAL);

        if (r > 0) {
            enviados += (size_t)r; /* cuando no se han enviado todos se actualiza el número de bytes enviados según lo que retorna send*/
        } else if (r == -1 && errno == EINTR) {
            continue;               /* una señal interrumpió la llamada */
        } else {
            return -1;              /* error real del socket */
        }
    }
    return 0;
}

int recibir_todo(int fd, void *buf, size_t n)
{
    char *p = buf;
    size_t recibidos = 0;

    while (recibidos < n) {
        ssize_t r = recv(fd, p + recibidos, n - recibidos, 0);

        if (r > 0) {/* misma lógica pq ajusta recibidos al valor de retorno de recv*/
            recibidos += (size_t)r;
        } else if (r == 0) {
            /* El otro extremo cerró la conexión.
             * Si no había llegado nada, es un cierre limpio entre mensajes.
             * Si el mensaje quedó a medias, se trata como error. */
            return (recibidos == 0) ? 0 : -1; /* si recibidos es 0, retorna 0. SI no, retorna -1*/
        } else if (errno == EINTR) {
            continue;
        } else {
            return -1;
        }
    }
    return 1;
}

int enviar_solicitud(int fd, const solicitud_t *s)
{
    return enviar_todo(fd, s, sizeof *s);
}

int recibir_solicitud(int fd, solicitud_t *s)
{
    int r = recibir_todo(fd, s, sizeof *s);

    if (r == 1)
        s->valor[TAM_VALORUSUARIO - 1] = '\0';  /* no confiar en el emisor */
    return r;
}

int enviar_respuesta(int fd, const respuesta_t *r)
{
    return enviar_todo(fd, r, sizeof *r);
}

int recibir_respuesta(int fd, respuesta_t *r)
{
    int res = recibir_todo(fd, r, sizeof *r);

    if (res == 1)
        r->registro[TAM_REGISTRO - 1] = '\0';   /* no confiar en el emisor */
    return res;
}
