/*
 * servidor.c — Servidor TCP concurrente (un hilo POSIX por cliente).
 *
 * Uso: ./bin/servidor [puerto] [ruta_csv]
 */
#include <arpa/inet.h>
#include <errno.h>
#include <math.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>

#include "protocolo.h"

typedef struct {
    int client_fd;
    const char *ruta_csv;
    char ip_cliente[INET6_ADDRSTRLEN];
    int puerto_cliente;
} cliente_ctx_t;

/* Compara una columna del CSV contra el valor buscado según el criterio */
static int coincide_criterio(int criterio, const char *campo, const char *valor)
{
    if (campo == NULL)
        return 0;

    if (criterio == CRITERIO_EDAD || criterio == CRITERIO_PESO) {
        char *fin1, *fin2;
        double a = strtod(campo, &fin1);
        double b = strtod(valor, &fin2);
        if (fin1 == campo || fin2 == valor)
            return 0;
        return fabs(a - b) < 1e-6;
    }

    /* Raza, color y género: comparación sin distinguir mayúsculas/minúsculas */
    return strcasecmp(campo, valor) == 0;
}

/* Recorre el CSV secuencialmente en disco y envía los resultados al cliente */
static int procesar_consulta(int fd, const char *ruta_csv, const solicitud_t *sol)
{
    FILE *fp = fopen(ruta_csv, "r");
    respuesta_t resp;

    if (fp == NULL) {
        memset(&resp, 0, sizeof resp);
        resp.tipo = RESP_ERROR;
        snprintf(resp.registro, sizeof resp.registro,
                 "No se pudo abrir el archivo CSV: %s", strerror(errno));
        return enviar_respuesta(fd, &resp);
    }

    char linea[TAM_REGISTRO];
    /* Saltar la línea de encabezado */
    if (fgets(linea, sizeof linea, fp) == NULL) {
        fclose(fp);
        memset(&resp, 0, sizeof resp);
        resp.tipo = RESP_SIN_RESULTADOS;
        return enviar_respuesta(fd, &resp);
    }

    int total = 0;
    int enviados = 0;

    while (fgets(linea, sizeof linea, fp) != NULL) {
        /* Quitar '\r' y '\n' finales */
        size_t len = strlen(linea);
        while (len > 0 && (linea[len - 1] == '\n' || linea[len - 1] == '\r'))
            linea[--len] = '\0';

        if (len == 0)
            continue;

        /* Copia temporal para tokenizar sin destruir la línea original */
        char copia[TAM_REGISTRO];
        strncpy(copia, linea, sizeof copia - 1);
        copia[sizeof copia - 1] = '\0';

        char *saveptr = NULL;
        char *campos[5] = {NULL, NULL, NULL, NULL, NULL};
        char *tok = strtok_r(copia, ",", &saveptr);
        for (int i = 0; i < 5 && tok != NULL; i++) {
            campos[i] = tok;
            tok = strtok_r(NULL, ",", &saveptr);
        }

        /* CRITERIO_RAZA=1 .. CRITERIO_GENERO=5 -> índices 0..4 */
        int idx = sol->criterio - 1;
        if (idx < 0 || idx >= 5)
            continue;

        if (coincide_criterio(sol->criterio, campos[idx], sol->valor)) {
            total++;
            if (enviados < MAX_RESULTADOS) {
                memset(&resp, 0, sizeof resp);
                resp.tipo = RESP_REGISTRO;
                snprintf(resp.registro, sizeof resp.registro, "%s", linea);
                if (enviar_respuesta(fd, &resp) == -1) {
                    fclose(fp);
                    return -1; /* cliente desconectado a mitad del envío */
                }
                enviados++;
            }
        }
    }

    fclose(fp);

    memset(&resp, 0, sizeof resp);
    if (total == 0) {
        resp.tipo = RESP_SIN_RESULTADOS;
    } else {
        resp.tipo = RESP_FIN;
        resp.total = total;
    }
    return enviar_respuesta(fd, &resp);
}

/* Hilo de atención exclusivo para un cliente */
static void *atender_cliente(void *arg)
{
    cliente_ctx_t *ctx = (cliente_ctx_t *)arg;
    int fd = ctx->client_fd;
    solicitud_t sol;
    respuesta_t resp;

    printf("[+] Cliente conectado desde %s:%d (fd=%d)\n",
           ctx->ip_cliente, ctx->puerto_cliente, fd);

    for (;;) {
        int r = recibir_solicitud(fd, &sol);

        if (r == 0) {
            /* Desconexión remota: el cliente cerró el socket */
            printf("[-] Cliente %s:%d cerró la conexión (recv == 0)\n",
                   ctx->ip_cliente, ctx->puerto_cliente);
            break;
        }
        if (r == -1) {
            /* Desconexión inesperada o error de red */
            fprintf(stderr, "[!] Error/desconexión inesperada con %s:%d: %s\n",
                    ctx->ip_cliente, ctx->puerto_cliente, strerror(errno));
            break;
        }

        if (sol.tipo == MSG_SALIR) {
            /* Desconexión normal controlada */
            memset(&resp, 0, sizeof resp);
            resp.tipo = RESP_FIN;
            enviar_respuesta(fd, &resp);
            printf("[-] Cliente %s:%d solicitó salida controlada\n",
                   ctx->ip_cliente, ctx->puerto_cliente);
            break;
        }

        if (sol.tipo == MSG_CONSULTA) {
            if (procesar_consulta(fd, ctx->ruta_csv, &sol) == -1) {
                fprintf(stderr, "[!] Fallo enviando respuesta a %s:%d\n",
                        ctx->ip_cliente, ctx->puerto_cliente);
                break;
            }
        } else {
            memset(&resp, 0, sizeof resp);
            resp.tipo = RESP_ERROR;
            snprintf(resp.registro, sizeof resp.registro, "Tipo de solicitud desconocido");
            if (enviar_respuesta(fd, &resp) == -1)
                break;
        }
    }

    if (close(fd) == -1)
        perror("close(client_fd)");

    free(ctx);
    return NULL;
}

int main(int argc, char *argv[])
{
    int puerto = PUERTO_DEFECTO;
    const char *ruta_csv = RUTA_CSV_DEFECTO;

    if (argc >= 2) {
        char *fin;
        long p = strtol(argv[1], &fin, 10);
        if (fin == argv[1] || *fin != '\0' || p < 1 || p > 65535) {
            fprintf(stderr, "Puerto inválido: %s\n", argv[1]);
            return EXIT_FAILURE;
        }
        puerto = (int)p;
    }
    if (argc >= 3) {
        ruta_csv = argv[2];
    }

    /* Verificar que el CSV existe y se puede leer antes de escuchar */
    FILE *test_fp = fopen(ruta_csv, "r");
    if (test_fp == NULL) {
        perror("No se pudo abrir el CSV inicial");
        return EXIT_FAILURE;
    }
    fclose(test_fp);

    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd == -1) {
        perror("socket");
        return EXIT_FAILURE;
    }

    /* Permite reiniciar el servidor rápido sin esperar TIME_WAIT */
    int opt = 1;
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof opt) == -1) {
        perror("setsockopt");
        close(listen_fd);
        return EXIT_FAILURE;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)puerto);

    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof addr) == -1) {
        perror("bind");
        close(listen_fd);
        return EXIT_FAILURE;
    }

    if (listen(listen_fd, BACKLOG) == -1) {
        perror("listen");
        close(listen_fd);
        return EXIT_FAILURE;
    }

    printf("Servidor escuchando en puerto %d usando '%s'...\n", puerto, ruta_csv);

    for (;;) {
        struct sockaddr_in cli_addr;
        socklen_t cli_len = sizeof cli_addr;

        int client_fd = accept(listen_fd, (struct sockaddr *)&cli_addr, &cli_len);
        if (client_fd == -1) {
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        cliente_ctx_t *ctx = malloc(sizeof *ctx);
        if (ctx == NULL) {
            perror("malloc");
            close(client_fd);
            continue;
        }

        ctx->client_fd = client_fd;
        ctx->ruta_csv = ruta_csv;
        inet_ntop(AF_INET, &cli_addr.sin_addr, ctx->ip_cliente, sizeof ctx->ip_cliente);
        ctx->puerto_cliente = ntohs(cli_addr.sin_port);

        pthread_t tid;
        int err = pthread_create(&tid, NULL, atender_cliente, ctx);
        if (err != 0) {
            fprintf(stderr, "pthread_create: %s\n", strerror(err));
            close(client_fd);
            free(ctx);
            continue;
        }

        /* El hilo libera sus propios recursos al terminar */
        pthread_detach(tid);
    }

    close(listen_fd);
    return EXIT_SUCCESS;
}