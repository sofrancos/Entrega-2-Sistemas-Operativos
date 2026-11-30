/*
 * servidor.c — Hilo principal del servidor TCP concurrente.
 *
 * Uso: ./bin/servidor [puerto] [ruta_csv]
 */
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "hilo_cliente.h"
#include "protocolo.h"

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
        int client_fd = accept(listen_fd, NULL, NULL);
        if (client_fd == -1) {
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        if (lanzar_hilo_cliente(client_fd, ruta_csv) == -1)
            close(client_fd);
    }

    close(listen_fd);
    return EXIT_SUCCESS;
}