#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "my_protocol.h"

void my_send(int socket, char* buffer, int len)
{
    int net_len = htonl(len);
    int ret, byte_sent = 0;
    
    ret = send(socket, &net_len, sizeof(net_len), 0);

    do {
        ret = send(socket, buffer + byte_sent, len - byte_sent, 0);

        byte_sent += ret;
    } while (byte_sent < len);
}

void my_recv(int socket, char* buffer, int len)
{
    int msg_lenght;
    int ret, byte_read = 0;

	ret = recv(socket, &msg_lenght, sizeof(msg_lenght), 0);

    msg_lenght = ntohl(msg_lenght);
    
	do {
		ret = recv(socket, buffer + byte_read, msg_lenght - byte_read, 0);

        byte_read += ret;
	} while(byte_read < msg_lenght);
}

