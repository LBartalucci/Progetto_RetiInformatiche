# Variabili
CC = gcc
CFLAGS = -Wall -g
LIBS = -lpthread # Aggiorna se hai librerie aggiuntive
OBJ_DIR = obj

# Sorgenti
CLIENT_SRC = client.c libclient/libclient.c libshared/libshared.c
SERVER_SRC = server.c libserver/player.c libserver/trivia.c libshared/libshared.c
SHARED_SRC = libshared/libshared.c

# Oggetti
CLIENT_OBJ = $(patsubst %.c, $(OBJ_DIR)/%.o, $(CLIENT_SRC))
SERVER_OBJ = $(patsubst %.c, $(OBJ_DIR)/%.o, $(SERVER_SRC))

# Target di default
all: client server

# Compilazione del client
client: $(CLIENT_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Compilazione del server
server: $(SERVER_OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS)

# Regola generica per creare gli oggetti
$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@) # Crea directory se non esiste
	$(CC) $(CFLAGS) -c $< -o $@

# Pulizia dei file generati
clean:
	rm -rf $(OBJ_DIR) client server

# Ricompila tutto
rebuild: clean all
