# LEEME — Práctica 2: Sockets, hilos y comunicación cliente-servidor

**Grupo:** _(nombre del grupo)_
**Integrantes:** _(nombre 1)_, _(nombre 2)_, _(nombre 3)_, _(nombre 4)_

## 1. Descripción del dataset
_(Qué contiene, de dónde sale, tamaño, columnas y criterios de búsqueda elegidos.)_

## 2. Compilación y ejecución
```bash
make                                  # compila bin/servidor y bin/cliente
./bin/servidor <puerto> data/dataset.csv
./bin/cliente <ip_servidor> <puerto>
```

## 3. Dirección y puerto utilizados
_(IP del computador servidor y puerto usados en las pruebas entre dos máquinas.)_

## 4. Protocolo de comunicación
_(Formato de consulta, parámetros, respuesta, "sin resultados" y orden de terminación.
Cómo se delimitan los mensajes dado que TCP es un flujo de bytes.)_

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
