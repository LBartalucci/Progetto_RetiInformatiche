#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "libshared.h"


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

/*
void check_errors(void *ret, error_code code) 
{
    switch (code) {
        case SOCKET:
            break;
        case BIND:
            break;
        case LISTEN:
            break;
        case ACCEPT:
            break;
		case SEND:
            break;
		case RECV:
            break;
		case SPRINTF:
            break;
		case MALLOC:
            break;
		case MUTEX_INIT:
            break;
		case PTHREAD_CREATE:
            break;
            case FILE_OPEN:
            break;
	}
}
*/
void remove_carriage_return(char str[])
{ 
	char* c = strchr(str, '\n');
	if (c != NULL) {
		*c = '\0';
	}
}
