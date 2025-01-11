#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "libshared.h"

int client_socket_init(struct sockaddr_in *server_addr, int port)
{
    int sd = socket(AF_INET, SOCK_STREAM, 0);

    memset(server_addr, 0, sizeof(*server_addr));
    server_addr->sin_family = AF_INET;
    server_addr->sin_port = htons(port);

    inet_pton(AF_INET, "127.0.0.1", &server_addr->sin_addr);

    return sd;
}

int server_socket_init(struct sockaddr_in *my_addr, size_t *addr_len)
{
    int sd = socket(AF_INET, SOCK_STREAM, 0);
    
    my_addr->sin_family = AF_INET;
    my_addr->sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, "127.0.0.1", &my_addr->sin_addr);

    bind(sd, (struct sockaddr *)my_addr, *addr_len);

    listen(sd, MAX_PLAYERS_WAITING);

    return sd;
}

void my_send(int socket, void* buffer, int len, net_protocol protocol)
{
    int net_len = htonl(len);
    int ret, byte_sent = 0;
    
    ret = send(socket, &net_len, sizeof(net_len), 0);
   
    if (protocol == TEXT)
    {
        do {
            ret = send(socket, (char*)(buffer) + byte_sent, len - byte_sent, 0);

            byte_sent += ret;
        } while (byte_sent < len);
    }
    else if (protocol == BINARY)
    {
        ret = send(socket, (int*)buffer, sizeof(int), 0);
    } 
}

void my_recv(int socket, void* buffer, int max_len, net_protocol protocol)
{
    int msg_len;
    int ret, byte_read = 0;

	ret = recv(socket, &msg_len, sizeof(msg_len), 0);
    msg_len = ntohl(msg_len);
    
    if (msg_len > max_len) 
    {
        //gestione errore
    }

    if (protocol == TEXT)
    {
        do {
		    ret = recv(socket, (char*)(buffer) + byte_read, msg_len - byte_read, 0);

            byte_read += ret;
	    } while(byte_read < msg_len);
    }
    else if (protocol == BINARY)
    {
        ret = recv(socket, (int*)buffer, sizeof(int), 0);
    }
	
}


