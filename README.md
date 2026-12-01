# Práctica 2 — Sockets, hilos y comunicación cliente-servidor

Sistemas Operativos · Ingeniería de Sistemas · Universidad Nacional de Colombia

Cliente y servidor TCP en C para Linux. El servidor atiende varios clientes a la vez, con un hilo POSIX por cliente, y responde consultas sobre un dataset CSV de gatos leyéndolo secuencialmente desde disco, sin cargarlo completo en memoria.

**Integrantes:** Sofía Franco, Julián Foglia, Mariana García, Carlos Romero

> La documentación de entrega (protocolo, estrategia de hilos, manejo de desconexiones y observaciones con herramientas de Linux) está en [LEEME.md](LEEME.md).

## Cómo funciona

```
 Computador A                         Computador B
┌──────────────┐    socket TCP    ┌───────────────────────────────┐
│   cliente    │ ◄──────────────► │ servidor                      │
│ menú / CLI   │    red IP        │  hilo principal: accept()     │
└──────────────┘                  │   ├─ hilo cliente 1 ─┐        │
                                  │   ├─ hilo cliente 2 ─┼─► CSV  │
                                  │   └─ hilo cliente n ─┘ (disco)│
                                  └───────────────────────────────┘
```

- El hilo principal del servidor solo ejecuta `socket → bind → listen → accept`. Por cada conexión crea un hilo (`pthread_create` + `pthread_detach`) que atiende a ese cliente hasta que sale o se desconecta.
- Cada consulta recorre el CSV con `fgets`, línea por línea, y envía hasta 30 coincidencias más el total encontrado.
- El cliente ofrece un menú que permite varias consultas en la misma conexión y una salida controlada.

## Estructura del repositorio

```
src/
  servidor.c       hilo principal: socket, bind, listen, accept
  hilo_cliente.c   un hilo por cliente: bucle de atención y desconexiones
  busqueda.c       búsqueda secuencial en el CSV
  cliente.c        cliente de línea de comandos
  menu.c           menú del cliente
  protocolo.c      envío y recepción de mensajes completos sobre TCP
include/           cabeceras de los módulos anteriores
data/              dataset CSV (no se sube; ver data/README.md)
docs/              plan de trabajo y evidencias de observación
LEEME.md           documentación de entrega
Makefile           compila bin/servidor y bin/cliente
```

## Requisitos

- Linux, `gcc` y `make`
- Soporte de hilos POSIX (`-pthread`, ya incluido en el Makefile)

## Obtener el dataset

El CSV no se sube al repositorio por su tamaño. Descárgalo de Drive y guárdalo como `data/cats_dataset.csv`. Las instrucciones están en [data/README.md](data/README.md).

## Compilar

```bash
make          # genera bin/servidor y bin/cliente
make clean    # borra bin/ y build/
```

## Ejecutar

**En el computador servidor:**

```bash
./bin/servidor [puerto] [ruta_csv]
# Por defecto: puerto 3535 y data/cats_dataset.csv
./bin/servidor 3535 data/cats_dataset.csv
```

**En el computador cliente:**

```bash
./bin/cliente <ip_servidor> <puerto>
./bin/cliente 192.168.1.10 3535
```

Para probar en una sola máquina, usa `127.0.0.1` como IP. La práctica exige demostrarlo también con cliente y servidor en dos computadores distintos. Si el cliente no conecta, revisa que el puerto esté abierto en el firewall del servidor.

## Consultas disponibles

| Opción | Criterio | Ejemplo |
|--------|----------|---------|
| 1 | Raza | `Persian` |
| 2 | Edad (años) | `3` |
| 3 | Peso (kg) | `7` |
| 4 | Color | `Tortoiseshell` |
| 5 | Género | `Female` |
| 0 | Salir | |

La búsqueda de textos no distingue mayúsculas de minúsculas. Si no hay coincidencias, el cliente lo indica explícitamente. Se muestran como máximo 30 registros por consulta y el servidor informa cuántas coincidencias hubo en total.
