#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "libshared.h"


void check_error(void *return_value, error_type type, void *context) 
{
    int ret;
    
    switch (type) 
    {
        case ERR_SOCKET:
            ret = *((int*)return_value);
            if (ret < 0) 
            {
                perror("Errore nella creazione del socket");
            }
            break;

        case ERR_BIND:
            ret = *((int*)return_value);
            if (ret < 0) 
            {
                perror("Errore nella bind");
            }
            break;

        case ERR_LISTEN:
            ret = *((int*)return_value);
            if (ret < 0) 
            {
                perror("Errore nella listen");
            }
            break;

        case ERR_CONNECT:
            ret = *((int*)return_value);
            if (ret < 0) 
            {
                perror("Errore nella connect");
            }
            break;

        case ERR_MALLOC:
            if (return_value == NULL) 
            { 
                perror("Errore nella malloc");
            }
            break;

        case ERR_SPRINTF:
            ret = *((int*)return_value);
            if (ret < 0) 
            {
                perror("Errore nella sprintf");
            }
            break;

        case ERR_MUTEXLOCK:
            ret = *((int*)return_value);
            if (return_value != 0) 
            { 
                perror("Errore nella mutex lock");
            }
            break;

        case ERR_MUTEXUNLOCK:
            ret = *((int*)return_value);
            if (return_value != 0) 
            { 
                perror("Errore nella mutex unlock");
            }
            break;

        case ERR_MUTEXINIT:
            ret = *((int*)return_value);
            if (return_value != 0) 
            { 
                perror("Errore nella mutex init");
            }
            break;

        case ERR_SEND:
            ret = *((int*)return_value);
            if (return_value != 0) 
            { 
                perror("Errore nella send");
            }
            break;

        case ERR_RECV:
            ret = *((int*)return_value);
            if (return_value != 0) 
            { 
                perror("Errore nella receive");
            }
            break;

        default:
            perror("Errore sconosciuto");
            break;
    }

    exit(EXIT_FAILURE);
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

void remove_carriage_return(char *buffer)
{ 
	char* c = strchr(buffer, '\n');
	
    if (c != NULL) 
    {
		*c = '\0';
	}
}
