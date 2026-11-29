# Práctica 2 — Sockets, hilos y comunicación cliente-servidor
# Uso:
#   make            compila servidor y cliente
#   make servidor   compila solo el servidor
#   make cliente    compila solo el cliente
#   make clean      borra binarios y objetos

CC      := gcc
CFLAGS  := -Wall -Wextra -pedantic -std=c11 -g -D_POSIX_C_SOURCE=200809L -Iinclude -pthread
LDFLAGS :=
# El servidor se enlaza con soporte para hilos POSIX
THREADS := -pthread

SRC_DIR := src
BIN_DIR := bin
OBJ_DIR := build

# Fuentes que solo usa el servidor (el cliente no debe enlazarlas)
SERVER_ONLY_SRC := $(SRC_DIR)/hilo_cliente.c $(SRC_DIR)/busqueda.c
SERVER_ONLY_OBJ := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SERVER_ONLY_SRC))

# Fuentes compartidas por cliente y servidor (protocolo, menú, utilidades)
COMMON_SRC := $(filter-out $(SRC_DIR)/servidor.c $(SRC_DIR)/cliente.c $(SERVER_ONLY_SRC),$(wildcard $(SRC_DIR)/*.c))
COMMON_OBJ := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(COMMON_SRC))

.PHONY: all clean servidor cliente

all: servidor cliente

servidor: $(BIN_DIR)/servidor
cliente:  $(BIN_DIR)/cliente

$(BIN_DIR)/servidor: $(OBJ_DIR)/servidor.o $(COMMON_OBJ) $(SERVER_ONLY_OBJ) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(THREADS) $^ -o $@ $(LDFLAGS)

$(BIN_DIR)/cliente: $(OBJ_DIR)/cliente.o $(COMMON_OBJ) | $(BIN_DIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(OBJ_DIR)/servidor.o: $(SRC_DIR)/servidor.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) $(THREADS) -c $< -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN_DIR) $(OBJ_DIR):
	mkdir -p $@

clean:
	rm -rf $(BIN_DIR) $(OBJ_DIR)
