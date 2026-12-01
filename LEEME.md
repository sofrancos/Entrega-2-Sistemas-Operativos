LEEME — Práctica 2: Sockets, hilos y comunicación cliente-servidor

Integrantes: Sofía Franco, Julián Foglia, Mariana García, Carlos Romero

1. Descripción del dataset

Se utilizó el dataset cats_dataset obtenido de https://www.kaggle.com/datasets/waqi786/cats-dataset, este cuenta con 5 columnas que contienen información respecto a la raza, edad, peso, género y color de distintos especímenes de gatos.

2. Compilación y ejecución

make                                  # compila bin/servidor y bin/cliente
./bin/servidor <puerto> data/cats_dataset.csv
./bin/cliente <ip_servidor> <puerto>


3. Dirección y puerto utilizados

Las pruebas entre dos computadores se hicieron. El servidor corrió en un computador con Ubuntu, IP 192.168.40.17, puerto 3535. El cliente corrió en otro computador con Windows, usando Ubuntu bajo WSL2, en la misma red local (IP 192.168.40.43 vista por el servidor). En el log del servidor, el hilo de atención registró las conexiones desde 192.168.40.43 y no desde 127.0.0.1. El puerto por defecto definido en protocolo.h es 3535.

4. Protocolo de comunicación

Según los criterios de la base de datos, existen criterios de raza, edad, color, peso y género. Se declaran esos criterios para la consulta, así como tamaños fijos para el mensaje del usuario, de los registros coincidentes y del resultado (muestra máx. 30 coincidencias); asimismo, se declaran 4 tipos de respuesta: registro, sin resultados, fin y error.

Se declaran también 2 tipos de solicitud: MSG_CONSULTA, para pedir una búsqueda, y MSG_SALIR, que es la orden de terminación controlada desde el cliente.

Se definen las estructuras de solicitud y respuesta para mostrar los criterios de la solicitud y los resultados respectivamente. Estas además toman el tipo de la solicitud (por ejemplo, MSG_SALIR o RESP_FIN). En cliente.c, se llaman las funciones recibir_respuesta y enviar_solicitud para comunicarse con el servidor; estas además implementan bucles y medidas para asegurar que se llene el tamaño completo de los arreglos a leer y que estos terminen con \0.

Consulta: el cliente envía MSG_CONSULTA con el criterio y el valor. El servidor responde con hasta 30 mensajes RESP_REGISTRO (uno por registro) seguidos de un RESP_FIN, cuyo campo total indica cuántas coincidencias había en todo el archivo. Si no hay coincidencias responde un único RESP_SIN_RESULTADOS, y si algo falla, un único RESP_ERROR con la descripción en el campo registro.

Salida: el cliente envía MSG_SALIR, el servidor confirma con RESP_FIN y cierra el socket de ese cliente; el cliente cierra el suyo al recibir la confirmación.
El cliente espera la respuesta completa antes de enviar la siguiente consulta, por lo que no se necesita un identificador de cliente ni de solicitud: cada cliente tiene su propio socket y TCP entrega los bytes en orden.

Delimitación de mensajes: todos los mensajes tienen tamaño fijo (sizeof(solicitud_t) y sizeof(respuesta_t)), así que no se usan separadores: un mensaje termina cuando se han recibido exactamente esos bytes. Como TCP es un flujo de bytes, una llamada a send() no corresponde necesariamente a una sola llamada a recv(), y cualquiera de las dos puede transferir menos bytes de los pedidos. Por eso enviar_todo y recibir_todo repiten la llamada hasta completar el tamaño del mensaje.

Para el servidor se utilizan (además de las llamadas propias de la gestión del socket) recibir_solicitud y enviar_respuesta. Estas funcionan de manera similar, implementando recibir_todo y enviar_todo y encargándose de que no se lean caracteres de más ni se salga del espacio de memoria asignado.

Para las funciones que implementan la lógica de enviar, se retorna 0 si se envió correctamente y -1 si hubo un error. Para la lógica de recibir, se retorna 1 si llegó completo, 0 si el otro extremo cerró conexión y -1 si hubo error.

Si el otro extremo cierra a mitad de un mensaje, recibir_todo lo trata como error (-1) y no como cierre normal. Si una señal interrumpe la llamada (EINTR) se vuelve a intentar. Los envíos usan la bandera MSG_NOSIGNAL: si el cliente ya cerró, send() retorna -1 en lugar de que el kernel envíe SIGPIPE, señal que terminaría el servidor completo.
Las estructuras se envían tal como están en memoria. Esto funciona porque cliente y servidor se compilan con gcc en Linux x86_64, donde int tiene el mismo tamaño y el mismo orden de bytes en ambas máquinas. El puerto sí se convierte al orden de bytes de red con htons().

Se manejó un menú principal encargado de permitirle al usuario realizar consultas y recibir resultados, funcionando en un ciclo while para realizar tantas consultas como desee dentro de la misma conexión.

5. Estrategia de creación y finalización de hilos

El hilo principal (src/servidor.c) crea el socket de escucha (socket, setsockopt con SO_REUSEADDR, bind, listen) y permanece en un ciclo infinito bloqueado en accept(). Cada vez que acepta una conexión, delega la atención a lanzar_hilo_cliente() (src/hilo_cliente.c):

Creación y paso de argumentos: se reserva en memoria dinámica (malloc) una estructura args_hilo_t con el descriptor del cliente (fd) y la ruta del CSV para evitar condiciones de carrera entre iteraciones de accept(). Luego se crea un hilo POSIX con pthread_create(). Si la creación falla, se libera args_hilo_t y el hilo principal cierra el socket del cliente.

Finalización sin hilos zombis: inmediatamente después de crear el hilo se llama a pthread_detach(), de modo que el sistema operativo libera automáticamente la pila y los recursos del hilo al terminar, sin obligar al hilo principal a bloquearse en pthread_join().

Recursos compartidos vs. propios: todos los hilos comparten el espacio de memoria y la tabla de descriptores, pero no modifican estado global compartido. Cada hilo copia la ruta del CSV a su pila local, libera args_hilo_t con free(), y en cada consulta abre y cierra su propio flujo FILE * sobre el CSV en modo solo lectura usando strtok_r() (reentrante / thread-safe).

6. Manejo de desconexiones y errores

El bucle de atender_cliente() (src/hilo_cliente.c) y las funciones de transporte (src/protocolo.c) contemplan los tres escenarios exigidos sin detener el servidor ni afectar a otros clientes:

Desconexión normal: el cliente envía MSG_SALIR (opción 0 o Ctrl+D). El hilo responde RESP_FIN para confirmar el cierre y sale del bucle.

Desconexión remota (recv() == 0): si el cliente cierra la conexión abruptamente (por ejemplo con Ctrl+C), recibir_solicitud() retorna 0 cuando no había bytes pendientes; el hilo lo registra en stderr y termina el ciclo.

Desconexión inesperada o error de red: si ocurre un corte a mitad de un mensaje o falla el socket (RST, pérdida de conectividad), recibir_solicitud() o enviar_respuesta() retornan -1. Los envíos utilizan MSG_NOSIGNAL para evitar que el kernel genere SIGPIPE y mate el proceso servidor completo. Si una señal interrumpe una llamada (EINTR), la operación se reintenta.

Liberación de recursos: en todos los caminos de salida, el hilo ejecuta close(fd) sobre el socket del cliente (verificando su retorno) y buscar_y_responder() garantiza fclose(fp) incluso si falla un envío a mitad de la consulta.

7. Observaciones con herramientas de Linux

Observación 1: Hilos concurrentes, descriptores y memoria (ps, pstree, ss, /proc)

Con el servidor activo en el puerto 8081 (PID 728441) y dos clientes conectados simultáneamente, ps -L, pstree, ss -tnp y /proc/728441/ mostraron:

3 hilos activos bajo el mismo PID: el hilo principal (TID 728441) y dos hilos de atención (TID 728509 y 728960), todos en estado Sl+ (dormidos esperando E/S).

Correspondencia socket–descriptor: ss -tnp reportó dos conexiones ESTAB asociadas a fd=4 y fd=5, los mismos descriptores listados como socket:[inode] en /proc/728441/fd junto al socket de escucha (fd=3).

Memoria física baja: /proc/728441/status registró VmRSS: 2100 kB (Threads: 3), confirmando que el dataset permanece en disco.

Liberación tras desconexión abrupta: al terminar uno de los clientes con Ctrl+C, el TID 728960, la conexión TCP y el fd=5 desaparecieron de inmediato, mientras el servidor y el otro cliente (fd=4) continuaron funcionando.

Observación 2: Llamadas al sistema y bloqueos (strace -f)

Ejecutando strace -f -e trace=network,clone,clone3,close ./bin/servidor 8081 data/cats-dataset/cats_dataset.csv con un cliente consultando raza Persian y cerrando luego con Ctrl+C, se verificó:

El hilo principal (736089) ejecutó socket() = 3, setsockopt(SO_REUSEADDR), bind(0.0.0.0:8081), listen(3, 8) y accept(3) = 4.

Al aceptarse el cliente, clone3() creó el hilo 736271 compartiendo CLONE_VM y CLONE_FILES, y el hilo principal volvió a quedar bloqueado en accept(3, ... <unfinished ...>).

El hilo 736271 leyó 136 bytes (solicitud_t), envió 30 respuestas RESP_REGISTRO de 1032 bytes con MSG_NOSIGNAL, cerró el archivo CSV (close(6) = 0) y envió RESP_FIN con total = 37.

Posteriormente quedó bloqueado en recvfrom(4 <unfinished ...>); al morir el cliente con Ctrl+C, recvfrom retornó 0, el hilo ejecutó close(4) = 0 y finalizó (exited with 0).

Las salidas completas y comandos usados se encuentran documentados en docs/observaciones.md.

Observación 3: Cliente (strace)

Ejecutando strace -e trace=network ./bin/cliente 192.168.40.17 3535 desde el computador con Windows (WSL2) se observó:

- socket() = 3 y connect(3, {sin_port=htons(3535), sin_addr=192.168.40.17}) = 0, la conexión TCP real al otro computador.
- sendto(3, ..., 136, MSG_NOSIGNAL) por cada solicitud (136 bytes, el tamaño de solicitud_t).
- Una recvfrom de 1032 bytes por cada respuesta (tamaño de respuesta_t), 30 registros más el RESP_FIN con total = 505.
- Una lectura parcial: recvfrom(3, ..., 1032) = 648, seguida de recvfrom(3, ..., 384) = 384. Un recv() devolvió menos bytes de los pedidos y recibir_todo repitió la llamada hasta completar el mensaje, lo que confirma que TCP es un flujo de bytes.
- Al salir con 0, sendto de MSG_SALIR (136 bytes) y recvfrom del RESP_FIN de confirmación.

8. Uso de herramientas de IA

Se utilizaron herramientas de IA como apoyo para consultar el uso de llamadas POSIX (setsockopt, strtok_r, pthread_detach), depurar errores de compilación/enlazado en el Makefile, estructurar el módulo del servidor y analizar las salidas obtenidas con strace, ss, ps y /proc. Todo el código y las pruebas fueron integrados, ejecutados y validados por los integrantes del grupo.