/*
 * servidor.c — Servidor TCP concurrente (un hilo POSIX por cliente).
 *
 * Pendiente (ver docs/plan.md para responsables):
 *   - socket() / bind() / listen() / accept() en el hilo principal
 *   - pthread_create() por cada cliente aceptado
 *   - búsqueda secuencial en el CSV (sin cargarlo completo en memoria)
 *   - manejo de desconexión normal, remota (recv() == 0) e inesperada
 */
#include <stdio.h>

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    printf("servidor: esqueleto inicial\n");
    return 0;
}
