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