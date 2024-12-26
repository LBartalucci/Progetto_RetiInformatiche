# Compilatore e flag
CC = gcc
CFLAGS = -Wall -Wextra -pedantic -g

# Directory
LIBCLIENT_DIR = libclient
LIBSERVER_DIR = libserver
LIBSHARED_DIR = libshared

# File sorgente
CLIENT_SOURCES = $(LIBCLIENT_DIR)/libclient.c client.c $(LIBSHARED_DIR)/libshared.c
SERVER_SOURCES = $(LIBSERVER_DIR)/player.c $(LIBSERVER_DIR)/quiz.c server.c $(LIBSHARED_DIR)/libshared.c

# File oggetto
CLIENT_OBJECTS = $(CLIENT_SOURCES:.c=.o)
SERVER_OBJECTS = $(SERVER_SOURCES:.c=.o)

# Eseguibili
CLIENT_EXEC = client
SERVER_EXEC = server

# Regole principali
all: $(SERVER_EXEC) $(CLIENT_EXEC)

# Regola per il server
$(SERVER_EXEC): $(SERVER_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

# Regola per il client
$(CLIENT_EXEC): $(CLIENT_OBJECTS)
	$(CC) $(CFLAGS) -o $@ $^

# Regola generica per i file oggetto
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Pulizia
clean:
	rm -f $(SERVER_OBJECTS) $(CLIENT_OBJECTS) $(SERVER_EXEC) $(CLIENT_EXEC)

# Pulizia approfondita
deep_clean: clean
	rm -f *~ $(LIBCLIENT_DIR)/*~ $(LIBSERVER_DIR)/*~ $(LIBSHARED_DIR)/*~
