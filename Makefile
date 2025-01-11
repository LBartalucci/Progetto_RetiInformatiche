# Variabili
CC = gcc
CFLAGS = -Wall -g
OBJ_DIR = obj

# File sorgenti
CLIENT_SOURCES = client.c modclient/libclient.c modshared/libshared.c
SERVER_SOURCES = server.c modserver/libserver.c modshared/libshared.c

# File oggetto
CLIENT_OBJECTS = $(CLIENT_SOURCES:%.c=$(OBJ_DIR)/%.o)
SERVER_OBJECTS = $(SERVER_SOURCES:%.c=$(OBJ_DIR)/%.o)

# Target
CLIENT_TARGET = client
SERVER_TARGET = server

# Regole
.PHONY: all clean

all: $(CLIENT_TARGET) $(SERVER_TARGET)

$(CLIENT_TARGET): $(CLIENT_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

$(SERVER_TARGET): $(SERVER_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(CLIENT_TARGET) $(SERVER_TARGET)
