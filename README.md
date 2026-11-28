# Práctica 2 — Sistemas Operativos (UNAL)

Cliente y servidor TCP en C con atención concurrente mediante hilos POSIX,
que consultan un dataset CSV sin cargarlo completo en memoria.

La documentación de entrega está en [LEEME.md](LEEME.md).

## Estructura
```
src/        cliente.c, servidor.c y módulos compartidos
include/    cabeceras (protocolo.h)
data/       dataset CSV (no se sube; ver data/README.md)
docs/       plan de trabajo y evidencias de observación
Makefile    compila bin/servidor y bin/cliente
```

## Compilar
```bash
make
```

## Cómo trabajamos con Git
1. Antes de empezar: `git switch main && git pull`
2. Crear una rama para la tarea: `git switch -c nombre/tarea` (ej. `ana/protocolo`)
3. Hacer commits pequeños con mensajes claros.
4. Subir la rama: `git push -u origin nombre/tarea`
5. Abrir un Pull Request hacia `main` y pedir que otro integrante lo revise.
6. Nadie hace push directo a `main`.
