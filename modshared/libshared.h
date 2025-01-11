#ifndef LIBSHARED_H
#define LIBSHARED_H

#include <netinet/in.h>

#define MAX_NAME_LEN 32
#define MAX_LINE_LEN 64
#define MAX_ERROR_LEN 64

#define SMALL_SEPARATOR "------------------\n"
#define BIG_SEPARATOR "------------------------------------\n"

#define SERVER_PORT 5678
#define MAX_PLAYERS_WAITING 8

typedef enum {TEXT, BINARY} net_protocol;

int client_socket_init(struct sockaddr_in*, int);
int server_socket_init(struct sockaddr_in*, size_t*);
void my_send(int, void*, int, net_protocol); 
void my_recv(int, void*, int, net_protocol);

#endif // LIBSHARED_H
