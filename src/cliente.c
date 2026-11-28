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

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    printf("cliente: esqueleto inicial\n");
    return 0;
}
