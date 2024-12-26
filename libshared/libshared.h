#ifndef MYPROT_H
#define MYPROT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>



//typedef enum {SOCKET, BIND, LISTEN, ACCEPT, SEND, RECV, SPRINTF, MALLOC, MUTEX_INIT, PTHREAD_CREATE, FILE_OPEN} error_code;


//void check_errors(void*, error_code);
void remove_carriage_return(char[]);


typedef enum {TEXT, BINARY} net_protocol;

void my_send(int, void*, int, net_protocol); 
void my_recv(int, void*, int, net_protocol);

#endif