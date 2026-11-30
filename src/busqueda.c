#include <errno.h>      // Manejo de códigos de error del sistema.
#include <math.h>       // Función fabs() para calcular valores absolutos.
#include <stdio.h>      // Operaciones sobre archivos y cadenas formateadas.
#include <stdlib.h>     // Función strtod() para convertir cadenas a double.
#include <string.h>     // Operaciones sobre cadenas y bloques de memoria.
#include <strings.h>    // Función strcasecmp() para comparar cadenas.

#include "busqueda.h"
#include "protocolo.h"

/*
 * Determina si el campo de un registro coincide con el valor
 * solicitado por el cliente, según el criterio de búsqueda.
 *
 * Retorna 1 si existe coincidencia y 0 en caso contrario.
 *
 * Es estática porque únicamente se utiliza dentro de este archivo.
 */
static int coincide_criterio(int criterio, const char *campo, const char *valor)
{
    // Si el campo no existe, no puede haber coincidencia.
    if (campo == NULL)
        return 0;

    // Los criterios de edad y peso requieren una comparación numérica.
    if (criterio == CRITERIO_EDAD || criterio == CRITERIO_PESO) {
        char *fin1, *fin2;

        // Convierte las cadenas de caracteres a números de tipo double.
        // Los punteros fin1 y fin2 indican dónde terminó cada conversión.
        double a = strtod(campo, &fin1);
        double b = strtod(valor, &fin2);

        // Si alguno de los punteros sigue apuntando al inicio de
        // su cadena, significa que no se pudo convertir ningún número.
        if (fin1 == campo || fin2 == valor)
            return 0;

        // Compara los números utilizando una tolerancia de 0.000001
        // para evitar problemas de precisión de punto flotante.
        return fabs(a - b) < 1e-6;
    }

    // Para los criterios textuales, compara las cadenas ignorando
    // las diferencias entre mayúsculas y minúsculas.
    return strcasecmp(campo, valor) == 0;
}

/*
 * Busca los registros de un archivo CSV que coincidan con el
 * criterio y el valor especificados en la solicitud del cliente.
 *
 * Parámetros:
 *   fd: descriptor utilizado para enviar las respuestas al cliente.
 *   ruta_csv: ruta del archivo CSV donde se realizará la búsqueda.
 *   sol: puntero a la estructura que contiene la solicitud.
 *
 * Envía como máximo MAX_RESULTADOS registros, pero contabiliza
 * todas las coincidencias encontradas en el archivo.
 *
 * Retorna el resultado de enviar la respuesta final, o -1 si
 * ocurre un error durante el envío de un registro.
 */
int buscar_y_responder(int fd, const char *ruta_csv, const solicitud_t *sol)
{
    // Abre el archivo CSV en modo de solo lectura.
    FILE *fp = fopen(ruta_csv, "r");

    // Estructura utilizada para construir las respuestas al cliente.
    respuesta_t resp;

    // Verifica si ocurrió un error al abrir el archivo.
    if (fp == NULL) {
        // Inicializa todos los bytes de la respuesta en cero.
        memset(&resp, 0, sizeof resp);

        // Indica que la respuesta corresponde a un error.
        resp.tipo = RESP_ERROR;

        // Construye un mensaje descriptivo utilizando el código
        // de error almacenado en errno.
        snprintf(resp.registro, sizeof resp.registro,
                 "No se pudo abrir el archivo CSV: %s", strerror(errno));

        // Envía el mensaje de error y termina la función.
        return enviar_respuesta(fd, &resp);
    }

    // Buffer utilizado para almacenar cada línea del archivo CSV.
    char linea[TAM_REGISTRO];

    // Lee y descarta la primera línea, correspondiente al encabezado.
    // Si no se puede leer, se responde que no hay resultados.
    if (fgets(linea, sizeof linea, fp) == NULL) {
        fclose(fp);

        memset(&resp, 0, sizeof resp);
        resp.tipo = RESP_SIN_RESULTADOS;

        return enviar_respuesta(fd, &resp);
    }

    // Número total de registros que coinciden con la solicitud.
    int total = 0;

    // Número de registros que efectivamente se enviaron al cliente.
    int enviados = 0;

    // Recorre el archivo CSV línea por línea hasta finalizar la lectura.
    while (fgets(linea, sizeof linea, fp) != NULL) {

        // Obtiene la longitud de la línea leída.
        size_t len = strlen(linea);

        // Elimina los caracteres de salto de línea '\n' y retorno
        // de carro '\r' que se encuentren al final de la cadena.
        // Esto permite manejar terminaciones de línea Unix y Windows.
        while (len > 0 && (linea[len - 1] == '\n' || linea[len - 1] == '\r'))
            linea[--len] = '\0';

        // Omite las líneas vacías del archivo.
        if (len == 0)
            continue;

        // Crea una copia de la línea porque strtok_r() modifica
        // la cadena sobre la cual realiza la separación de campos.
        // La línea original se conserva para enviarla al cliente.
        char copia[TAM_REGISTRO];

        strncpy(copia, linea, sizeof copia - 1);

        // Garantiza que la copia termine con el carácter nulo.
        copia[sizeof copia - 1] = '\0';

        // Puntero utilizado por strtok_r() para conservar el estado
        // de la separación entre llamadas consecutivas.
        char *saveptr = NULL;

        // Arreglo de punteros a los cinco campos del registro CSV.
        // Los campos que no se encuentren permanecerán como NULL.
        char *campos[5] = {NULL, NULL, NULL, NULL, NULL};

        // Obtiene el primer campo utilizando la coma como delimitador.
        char *tok = strtok_r(copia, ",", &saveptr);

        // Separa la línea en un máximo de cinco campos.
        for (int i = 0; i < 5 && tok != NULL; i++) {

            // Almacena un puntero al campo encontrado.
            campos[i] = tok;

            // Obtiene el siguiente campo de la misma cadena.
            // NULL indica que debe continuar la separación anterior.
            tok = strtok_r(NULL, ",", &saveptr);
        }

        // Convierte el criterio de búsqueda en un índice del arreglo.
        // Los criterios comienzan en 1 y los índices del arreglo en 0.
        int idx = sol->criterio - 1;

        // Verifica que el índice corresponda a uno de los cinco campos.
        // Evita acceder a posiciones fuera de los límites del arreglo.
        if (idx < 0 || idx >= 5)
            continue;

        // Comprueba si el campo seleccionado coincide con el valor
        // solicitado por el cliente.
        if (coincide_criterio(sol->criterio, campos[idx], sol->valor)) {

            // Incrementa el número total de coincidencias,
            // independientemente del límite de registros enviados.
            total++;

            // Solo envía registros mientras no se haya alcanzado
            // el máximo de resultados permitido por el protocolo.
            if (enviados < MAX_RESULTADOS) {

                // Limpia la estructura antes de reutilizarla.
                memset(&resp, 0, sizeof resp);

                // Indica que la respuesta contiene un registro encontrado.
                resp.tipo = RESP_REGISTRO;

                // Copia la línea original completa a la respuesta,
                // conservando todos los campos del registro.
                snprintf(resp.registro, sizeof resp.registro, "%s", linea);

                // Envía el registro al cliente y verifica si ocurrió
                // algún error durante la comunicación.
                if (enviar_respuesta(fd, &resp) == -1) {

                    // Cierra el archivo antes de terminar la función
                    // para evitar una fuga de recursos.
                    fclose(fp);
                    return -1;
                }

                // Incrementa el contador únicamente después de
                // haber enviado correctamente el registro.
                enviados++;
            }
        }
    }

    // Cierra el archivo una vez terminada la búsqueda.
    fclose(fp);

    // Prepara la respuesta final que recibirá el cliente.
    memset(&resp, 0, sizeof resp);

    if (total == 0) {

        // Notifica que no se encontraron registros coincidentes.
        resp.tipo = RESP_SIN_RESULTADOS;

    } else {

        // Notifica que la búsqueda y el envío de registros finalizaron.
        resp.tipo = RESP_FIN;

        // Informa el número total de coincidencias, incluyendo
        // aquellas que no se enviaron por el límite MAX_RESULTADOS.
        resp.total = total;
    }

    // Envía la respuesta final y retorna el resultado de la operación.
    return enviar_respuesta(fd, &resp);
}