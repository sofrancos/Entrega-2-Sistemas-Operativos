# LEEME — Práctica 2: Sockets, hilos y comunicación cliente-servidor


**Integrantes:** Sofía Franco, Julián Foglia, Mariana García, Carlos Romero

## 1. Descripción del dataset
Se utilizó el dataset cats_dataset obtenido de https://www.kaggle.com/datasets/waqi786/cats-dataset, este cuenta con 5 columnas que contienen información respecto a la raza, edad, peso, género y color de distintos especímenes de gatos.


## 2. Compilación y ejecución
```bash
make                                  # compila bin/servidor y bin/cliente
./bin/servidor <puerto> data/dataset.csv
./bin/cliente <ip_servidor> <puerto>
```

## 3. Dirección y puerto utilizados
_(IP del computador servidor y puerto usados en las pruebas entre dos máquinas.)_

## 4. Protocolo de comunicación

Según los criterios de la base de datos, existen criterios de raza, edad, color, peso y género. Se declaran esos criterios para la consulta, así como tamaños fijos para el mensaje del usuario, de los registros coincidentes y del resultado (muestra máx 30 coincidencias), así mismo, se declaran 4 tipos de rta: registro, sin resultados, fin, y error.

Se declaran también 2 tipos de solicitud: `MSG_CONSULTA`, para pedir una búsqueda, y `MSG_SALIDA`, que es la orden de terminación controlada desde el cliente.


Se definen las estructuras de solicitud y respuesta para mostrar los criterios de la solicitud y los resultados respectivamente. Estad además toman el tipo de la solicitud (por ej, MSG_SALIDA o RESP_FIN) En cliente.c, se llaman las funciones recibir_respuesta y enviar_solicitud para comunicarse con el servidor, estas además implementan bucles y medidas para asegurar que se llene el tamaño completo de los arreglos a leer, y que estos terminen con /0.


**Consulta:** el cliente envía `MSG_CONSULTA` con el criterio y el valor. El servidor responde con hasta 30 mensajes `RESP_REGISTRO` (uno por registro) seguidos de un `RESP_FIN`, cuyo campo `total` indica cuántas coincidencias había en todo el archivo. Si no hay coincidencias responde un único `RESP_SIN_RESULTADOS`, y si algo falla, un único `RESP_ERROR` con la descripción en el campo `registro`.
**Salida:** el cliente envía `MSG_SALIDA`, el servidor confirma con `RESP_FIN` y cierra el socket de ese cliente; el cliente cierra el suyo al recibir la confirmación.
El cliente espera la respuesta completa antes de enviar la siguiente consulta, por lo que no se necesita un identificador de cliente ni de solicitud: cada cliente tiene su propio socket y TCP entrega los bytes en orden.

**Delimitación de mensajes:** todos los mensajes tienen tamaño fijo (`sizeof(solicitud_t)` y `sizeof(respuesta_t)`), así que no se usan separadores: un mensaje termina cuando se han recibido exactamente esos bytes. Como TCP es un flujo de bytes, una llamada a `send()` no corresponde necesariamente a una sola llamada a `recv()`, y cualquiera de las dos puede transferir menos bytes de los pedidos. Por eso `enviar_todo` y `recibir_todo` repiten la llamada hasta completar el tamaño del mensaje.


Para el servidor, se implementarán (además de las que ya se tienen que implementar por la estructura del socket), recibir_solicitud, y enviar_respuesta. Estas funcionan de manera similar, implementando recibir_todo y enviar_todo y encargándose de que no se lean carácteres de más y de que no se salga del espacio de memoria asignado. 

Para las funciones que implementan la lógica de enviar, se retorna 0 si se envió correctamente y -1 si hubo un error. Para la lógica de recibir, se retorna 1 si llegó completo, 0 si el otro extremo cerró conexión y -1 si hubo error.

Si el otro extremo cierra a mitad de un mensaje, recibir_todo lo trata como error (-1) y no como cierre normal. Si una señal interrumpe la llamada se vuelve a intentar. Los envíos usan la bandera `MSG_NOSIGNAL`: si el cliente ya cerró, `send()` retorna -1 en lugar de que el kernel envíe `SIGPIPE`, señal que terminaría el servidor completo.
Las estructuras se envían tal como están en memoria. Esto funciona porque cliente y servidor se compilan con gcc en Linux x86_64, donde `int` tiene el mismo tamaño y el mismo orden de bytes en ambas máquinas. El puerto sí se convierte al orden de bytes de red con `htons()`.

Se manejó un menú principal que se encargaba de permitirle al usuario realizar y responder llamados, funcionando con un while para que se pueda hacer tantas veces como quiera.

## 5. Estrategia de creación y finalización de hilos
_(pthread_create por cliente, uso de pthread_detach o pthread_join, recursos por hilo.)_

## 6. Manejo de desconexiones y errores
_(Desconexión normal, remota con recv() == 0 e inesperada; cierre de descriptores
y liberación de memoria.)_

## 7. Observaciones con herramientas de Linux
_(Mínimo dos observaciones concretas: strace, ss, lsof, ps/pstree, /proc/<pid>/, top/htop.)_

### Observación 1
### Observación 2

## 8. Uso de herramientas de IA
_(Declaración breve del uso significativo de herramientas de IA, según las reglas del curso.)_
