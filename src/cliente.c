/*
 * cliente.c — Cliente TCP con menú de consultas por línea de comandos.
 *
 * Uso previsto: ./bin/cliente <ip_o_host_servidor> <puerto>
 *
 * Pendiente (ver docs/plan.md para responsables):
 *   - socket() / connect() al servidor
 *   - menú con al menos dos criterios de búsqueda
 *   - envío de consultas y recepción de respuestas según el protocolo
 *   - orden de terminación controlada
 */

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <strings.h>
#include <unistd.h>
#include <string.h>
#include <netdb.h>

#include "protocolo.h"
#include "menu.h"

int main(int argc, char *argv[])
{
        /* CAMBIAR si se decide pedir IP y puerto por teclado en vez de argumentos */
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <ip_servidor> <puerto>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    const char *ip_servidor = argv[1];  
    char *fin; 
    
    long puerto = strtol(argv[2], &fin, 10);
    if (fin == argv[2] || *fin != '\0' || puerto < 1 || puerto > 65535) {
        fprintf(stderr, "Puerto inválido: %s (debe estar entre 1 y 65535)\n", argv[2]);
        exit(EXIT_FAILURE);
    }   

    int fd, r;
    /* Para recibir tanto v4 como v6, utilizamos sockaddr_storage que utiliza un puntero que puede ser casteado a cualquier estructura sockaddr*/
    struct sockaddr_storage server; 

    struct sockaddr_in *v4 = (struct sockaddr_in *)&server;

    struct sockaddr_in6 *v6 = (struct sockaddr_in6  *)&server; /* asigna los dos punteros a la misma direccion de server para comparar después y ver qué tipo es server*/
    
    socklen_t addrlen;
    memset(&server, 0, sizeof(server));

/*Evalúa el tipo de dirección y en base a eso crea la estructura*/

    if (inet_pton(AF_INET, ip_servidor, &v4->sin_addr) == 1) {          /* IPv4? */
        v4->sin_family = AF_INET;
        v4->sin_port   = htons(puerto);
        addrlen = sizeof(struct sockaddr_in);
    } else if (inet_pton(AF_INET6, ip_servidor, &v6->sin6_addr) == 1) {  /* IPv6? */
        v6->sin6_family = AF_INET6;
        v6->sin6_port   = htons(puerto);
        addrlen = sizeof(struct sockaddr_in6);
    } else {
        fprintf(stderr, "IP inválida: %s\n", ip_servidor);
        exit(EXIT_FAILURE);
    }


    fd = socket(server.ss_family, SOCK_STREAM, 0);
    if(fd == -1){
        perror("Error en socket");
        exit(EXIT_FAILURE);
    }

    r = connect(fd, (struct sockaddr *)&server, addrlen);
    if(r == -1){
        perror("Error en connect");
        exit(EXIT_FAILURE);
    }

    solicitud_t sol;
    respuesta_t resp;
    int servidor_caido = 0;

    /* 1. ciclo del menú: varias consultas en la misma conexión */
    while (!servidor_caido) {
        menu_leer_solicitud(&sol);   /* llena tipo, criterio y valor (o MSG_SALIR) */

        if (enviar_solicitud(fd, &sol) == -1) {
            perror("enviar_solicitud");
            servidor_caido = 1;
            break;
        }

        /* Salida controlada: se espera la confirmación del servidor */
        if (sol.tipo == MSG_SALIR) {
            r = recibir_respuesta(fd, &resp);
            if (r == 1 && resp.tipo == RESP_FIN)
                printf("Conexión cerrada correctamente.\n");
            else
                printf("El servidor no confirmó la salida.\n");
            break;
        }

        /* 2. recibir hasta que el servidor diga que terminó */
        int seguir = 1;
        int mostrados = 0;
        while (seguir) {
            r = recibir_respuesta(fd, &resp);
            if (r == 0)  { printf("El servidor cerró la conexión\n"); servidor_caido = 1; break; }
            if (r == -1) { perror("recibir_respuesta"); servidor_caido = 1; break; }

            switch (resp.tipo) {
            case RESP_REGISTRO:
                menu_mostrar_registro(resp.registro);
                mostrados++;
                break;
            case RESP_FIN:
                menu_mostrar_cierre(RESP_FIN, NULL, mostrados, resp.total);
                seguir = 0;
                break;
            case RESP_SIN_RESULTADOS:
                menu_mostrar_cierre(RESP_SIN_RESULTADOS, NULL, 0, 0);
                seguir = 0;
                break;
            default:   /* RESP_ERROR o un tipo desconocido */
                menu_mostrar_cierre(resp.tipo, resp.registro, 0, 0);
                seguir = 0;
                break;
            }
        }
    }


    if(close(fd)==-1){perror("no se cerró bien en cliente");    }


    return 0;
}
