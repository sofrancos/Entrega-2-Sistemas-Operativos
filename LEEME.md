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
