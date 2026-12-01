Evidencias de observación

Nota: Pruebas iniciales ejecutadas en entorno local (127.0.0.1, puerto 8081). Reemplazar o complementar con las salidas en red entre dos computadores para la entrega final.

Observación 1: Hilos concurrentes, sockets, descriptores y memoria (ps, pstree, ss, /proc)

Fecha: 2026-11-30

Responsable: Julián Foglia

Escenario: Servidor escuchando en el puerto 8081 con data/cats-dataset/cats_dataset.csv. Se conectaron 2 clientes simultáneamente (uno realizó una consulta por raza Persian y ambos permanecieron en el menú). Luego se terminó abruptamente el segundo cliente con Ctrl+C.

Comandos ejecutados (con 2 clientes conectados)

PID=$(pidof servidor)
ps -L -p $PID -o pid,tid,stat,comm
pstree -p $PID
ss -tnp | grep servidor
ls -l /proc/$PID/fd
grep -E "VmRSS|VmSize|Threads" /proc/$PID/status


Salida relevante (2 clientes activos)

=== 1. HILOS CON 2 CLIENTES (ps -L) ===
    PID     TID STAT COMMAND
 728441  728441 Sl+  servidor
 728441  728509 Sl+  servidor
 728441  728960 Sl+  servidor

=== 2. ARBOL DE HILOS (pstree) ===
servidor(728441)─┬─{servidor}(728509)
                 └─{servidor}(728960)

=== 3. CONEXIONES TCP (ss) ===
ESTAB 0      0          127.0.0.1:8081        127.0.0.1:55546 users:(("servidor",pid=728441,fd=4))
ESTAB 0      0          127.0.0.1:8081        127.0.0.1:43302 users:(("servidor",pid=728441,fd=5))

=== 4. DESCRIPTORES ABIERTOS (/proc/fd) ===
0 -> /dev/pts/3
1 -> /dev/pts/3
2 -> /dev/pts/3
3 -> socket:[2550261]
4 -> socket:[2550262]
5 -> socket:[2550263]

=== 5. MEMORIA Y HILOS (/proc/status) ===
VmSize:   166624 kB
VmRSS:      2100 kB
Threads:        3


Salida tras terminar abruptamente 1 cliente (Ctrl+C)

ps -L -p $PID -o pid,tid,stat,comm
ss -tnp | grep servidor
ls -l /proc/$PID/fd


    PID     TID STAT COMMAND
 728441  728441 Sl+  servidor
 728441  728509 Sl+  servidor

ESTAB 0      0          127.0.0.1:8081        127.0.0.1:55546 users:(("servidor",pid=728441,fd=4))

0 -> /dev/pts/3
1 -> /dev/pts/3
2 -> /dev/pts/3
3 -> socket:[2550261]
4 -> socket:[2550262]


Interpretación

Concurrencia por hilos: el servidor opera como un único proceso (PID 728441) con 3 hilos (Threads: 3): el hilo principal (TID 728441) bloqueado en accept() y dos hilos trabajadores (TID 728509 y 728960) en estado Sl+ (dormidos en espera de E/S sin consumir CPU).

Sockets como descriptores: /proc/728441/fd muestra fd 3 para el socket de escucha y fd 4/fd 5 para cada cliente, coincidiendo exactamente con ss -tnp.

Uso de memoria: VmRSS se mantiene en 2100 kB (~2.1 MB), evidenciando que el CSV se lee secuencialmente desde disco y no se carga completo en RAM.

Liberación sin fugas: al matar el segundo cliente con Ctrl+C, desaparecen el TID 728960, la conexión en el puerto efímero 43302 y el descriptor fd 5, mientras el servidor y el cliente restante (fd 4, TID 728509) continúan operando normalmente.

Observación 2: Secuencia de llamadas al sistema, bloqueos y protocolo en bytes (strace)

Fecha: 2026-11-30

Responsable: Julián Foglia

Escenario: Arranque del servidor bajo strace -f, conexión de un cliente, ejecución de una consulta por raza (Persian, 37 coincidencias totales en el CSV) y terminación abrupta del cliente con Ctrl+C.

Comando ejecutado

strace -f -e trace=network,clone,clone3,close ./bin/servidor 8081 data/cats-dataset/cats_dataset.csv


Salida relevante (filtrada)

socket(AF_INET, SOCK_STREAM, IPPROTO_IP) = 3
setsockopt(3, SOL_SOCKET, SO_REUSEADDR, [1], 4) = 0
bind(3, {sa_family=AF_INET, sin_port=htons(8081), sin_addr=inet_addr("0.0.0.0")}, 16) = 0
listen(3, 8)                            = 0
accept(3, NULL, NULL)                   = 4
clone3({flags=CLONE_VM|CLONE_FS|CLONE_FILES|CLONE_SIGHAND|CLONE_THREAD|..., stack_size=0xffff80, ...}) = 736271
[pid 736089] accept(3, NULL, NULL <unfinished ...>
[pid 736271] getpeername(4, {sa_family=AF_INET, sin_port=htons(37508), sin_addr=inet_addr("127.0.0.1")}, [128 => 16]) = 0
[pid 736271] recvfrom(4, "\1\0\0\0\1\0\0\0Persian\0...", 136, 0, NULL, NULL) = 136
[pid 736271] sendto(4, "\1\0\0\0\0\0\0\0Persian,13,6,Sable,Femal"..., 1032, MSG_NOSIGNAL, NULL, 0) = 1032
... (29 llamadas sendto adicionales de 1032 bytes con los registros restantes) ...
[pid 736271] close(6)                   = 0
[pid 736271] sendto(4, "\2\0\0\0%\0\0\0\0...", 1032, MSG_NOSIGNAL, NULL, 0) = 1032
[pid 736271] recvfrom(4 <unfinished ...>
... (el cliente termina con Ctrl+C) ...
[pid 736271] <... recvfrom resumed>, "", 136, 0, NULL, NULL) = 0
[pid 736271] close(4)                   = 0
[pid 736271] +++ exited with 0 +++


Interpretación

Ciclo de sockets y bloqueo concurrente: el hilo principal (736089) ejecuta socket() -> setsockopt(SO_REUSEADDR) -> bind() -> listen(3, 8) -> accept(3) = 4. Tras crear el hilo 736271 mediante clone3() (compartiendo espacio de direcciones CLONE_VM y tabla de descriptores CLONE_FILES), vuelve inmediatamente a bloquearse en accept(3, ... <unfinished ...>).

Protocolo y acceso a disco: el hilo 736271 recibe exactamente 136 bytes (solicitud_t: tipo=1, criterio=1, "Persian"), responde 30 mensajes RESP_REGISTRO de 1032 bytes usando MSG_NOSIGNAL, cierra el archivo CSV (close(6) = 0) y envía RESP_FIN (tipo=2, total=37 representado en ASCII como '%', 0x25).

Detección de desconexión: tras la consulta el hilo queda bloqueado en recvfrom(4 <unfinished ...>). Al cerrarse el cliente con Ctrl+C, recvfrom retorna 0, el hilo ejecuta close(4) = 0 y finaliza limpiamente sin afectar al hilo principal.


---

# Observación: prueba entre dos computadores (cliente y servidor)

**Fecha:** 30/11/2026
**Quién la tomó:** Mariana García
**Qué se probaba:** conexión TCP real entre dos computadores de la misma red local, y comportamiento del cliente observado con `strace`.

## Escenario

| | Servidor | Cliente |
|---|---|---|
| Sistema | Ubuntu (Linux nativo) | Ubuntu bajo WSL2, dentro de Windows |
| Red | Wi-Fi, `192.168.40.17/24` | Misma red local; el servidor lo ve como `192.168.40.43` |
| Ejecutable | `./bin/servidor 3535 data/cats_dataset.csv` | `./bin/cliente 192.168.40.17 3535` |
| Firewall | `ufw` inactivo | Sin cambios |

La IP del servidor se obtuvo con `ip -4 addr show | grep inet` (interfaz `wlp1s0`, dirección dinámica). Antes de usar el cliente, desde el computador cliente se comprobó la red con `ping` y con `nc -vz 192.168.40.17 3535`.

## Parte 1: log del servidor

El servidor se arrancó y se hicieron varias conexiones desde el computador cliente:

```
$ ./bin/servidor 3535 data/cats_dataset.csv
Servidor escuchando en puerto 3535 usando 'data/cats_dataset.csv'...
[hilo 7eadabbff6c0] cliente conectado: 192.168.40.43:64726
[hilo 7eadabbff6c0] 192.168.40.43:64726 cerró la conexión (recv()==0)
[hilo 7eadabbff6c0] hilo terminado
[hilo 7eadabbff6c0] cliente conectado: 192.168.40.43:64722
[hilo 7eadabbff6c0] 192.168.40.43:64722 salió con MSG_SALIR
[hilo 7eadabbff6c0] hilo terminado
[hilo 7eadabbff6c0] cliente conectado: 192.168.40.43:64688
[hilo 7eadabbff6c0] 192.168.40.43:64688 salió con MSG_SALIR
[hilo 7eadabbff6c0] hilo terminado
[hilo 7eadabbff6c0] cliente conectado: 192.168.40.43:64740
[hilo 7eadabbff6c0] 192.168.40.43:64740 salió con MSG_SALIR
[hilo 7eadabbff6c0] hilo terminado
```

### Análisis

- **Conexión desde otra máquina.** Todas las conexiones llegan desde `192.168.40.43`, no desde `127.0.0.1`. La IP que ve el servidor es la del computador físico con Windows, porque WSL2 traduce las conexiones salientes (NAT).
- **Dos tipos de cierre.** La primera conexión terminó con `recv()==0`: el cliente cerró el socket sin enviar `MSG_SALIR` (correspondió a la comprobación con `nc`, que se conecta y cierra sin enviar datos). Las otras tres terminaron con `MSG_SALIR`, que es la salida controlada desde la opción 0 del menú.
- **Cada cliente tiene su hilo, que termina al desconectarse.** Cada conexión imprime `cliente conectado` y `hilo terminado`.
- **El identificador de hilo se repite** (`7eadabbff6c0`) porque los clientes se conectaron uno después de otro. Cuando un hilo detached termina, su pila se libera y el sistema puede reutilizar la misma dirección para el hilo siguiente. No indica que se esté usando un único hilo.

## Parte 2: `strace` del cliente

Comando, ejecutado en el computador cliente:

```
strace -e trace=network ./bin/cliente 192.168.40.17 3535
```

Se hizo una consulta por género (`Male`) y luego se salió con la opción `0`. Salida relevante (se recortaron los datos de los registros):

```
socket(AF_INET, SOCK_STREAM, IPPROTO_IP) = 3
connect(3, {sa_family=AF_INET, sin_port=htons(3535), sin_addr=inet_addr("192.168.40.17")}, 16) = 0

Opción: 5
Género: Male
sendto(3, "\1\0\0\0\5\0\0\0Male\0\0\0\0\0..."..., 136, MSG_NOSIGNAL, NULL, 0) = 136
recvfrom(3, "\1\0\0\0\0\0\0\0Ragdoll,10,8,Tabby,Male\0"..., 1032, 0, NULL, NULL) = 1032
recvfrom(3, "\1\0\0\0\0\0\0\0Abyssinian,12,3,Tabby,Ma"..., 1032, 0, NULL, NULL) = 1032
   ... (se repite hasta 30 registros) ...
recvfrom(3, "\1\0\0\0\0\0\0\0Cornish Rex,6,9,Pointed,"..., 1032, 0, NULL, NULL) = 648
recvfrom(3, "\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0..."..., 384, 0, NULL, NULL) = 384
   ... (continúan los registros) ...
recvfrom(3, "\2\0\0\0\371\1\0\0\0\0\0\0\0\0\0\0..."..., 1032, 0, NULL, NULL) = 1032
Se encontraron 505 resultado(s) (se muestran los primeros 30).

Opción: 0
sendto(3, "\2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0..."..., 136, MSG_NOSIGNAL, NULL, 0) = 136
recvfrom(3, "\2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0..."..., 1032, 0, NULL, NULL) = 1032
Conexión cerrada correctamente.
+++ exited with 0 +++
```

### Análisis

- **Conexión TCP real.** `socket()` devuelve el descriptor 3 y `connect()` retorna 0 hacia `192.168.40.17:3535`. Es el mismo número de descriptor que en el servidor representa un socket: en Linux los sockets son descriptores de archivo y se usan con las mismas llamadas (`send`/`recv`, `close`).
- **Tamaño fijo de los mensajes.** Cada solicitud es un `sendto` de **136 bytes** (`sizeof(solicitud_t)`) y cada respuesta es un `recvfrom` de **1032 bytes** (`sizeof(respuesta_t)`). Por eso el protocolo no necesita separadores.
- **Estructura de la respuesta.** El primer entero de cada respuesta es el tipo. En los registros es `\1` (`RESP_REGISTRO`). La última respuesta empieza con `\2\0\0\0\371\1`: tipo 2 (`RESP_FIN`) y el campo `total` con `\371\1` = 0x1F9 = **505**, el número que imprime el cliente. Se enviaron 30 registros (`MAX_RESULTADOS`), pero el servidor contó las 505 coincidencias del archivo.
- **Un `recv()` devolvió menos bytes de los pedidos.** Se pidieron 1032 bytes y `recvfrom` devolvió **648**. La función `recibir_todo` volvió a llamar a `recv()` pidiendo los **384** que faltaban (648 + 384 = 1032). Es evidencia de que TCP es un flujo de bytes: una llamada a `recv()` no corresponde necesariamente a un mensaje completo, y por eso el programa repite la lectura hasta completar el tamaño del mensaje.
- **Salida controlada.** Al elegir `0`, el cliente envía `MSG_SALIR` (tipo `\2`, 136 bytes) y recibe el `RESP_FIN` de confirmación antes de cerrar. El servidor lo registró como `salió con MSG_SALIR` (parte 1).
- **Envío con `MSG_NOSIGNAL`.** Todos los `sendto` usan esa bandera, de modo que enviar a un servidor ya caído devuelve un error en lugar de matar el proceso con `SIGPIPE`.

## Limitaciones de esta observación

- Esta captura no incluye dos clientes simultáneos ni la comprobación de la memoria (`VmRSS`).