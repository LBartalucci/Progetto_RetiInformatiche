CC = gcc
CFLAGS = -Wall -Ilibserver -Ilibclient -Ilibshared
LIBSERVER = libserver/player.c libserver/quiz.c
LIBSHARED = libshared/my_protocol.c libshared/utils.c
LIBCLIENT = libclient/libclient.c

all: server client

server: server.c $(LIBSERVER) $(LIBSHARED)
	$(CC) $(CFLAGS) -o server server.c $(LIBSERVER) $(LIBSHARED)

client: client.c $(LIBCLIENT) $(LIBSHARED)
	$(CC) $(CFLAGS) -o client client.c $(LIBCLIENT) $(LIBSHARED)

clean:
	rm -f server client
