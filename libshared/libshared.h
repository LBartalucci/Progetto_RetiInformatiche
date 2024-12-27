#ifndef LIBSHR_H
#define LIBSHR_H

typedef enum {
    ERR_SOCKET,
    ERR_BIND,
    ERR_LISTEN,
    ERR_CONNECT,
    ERR_MALLOC,
    ERR_SPRINTF,
    ERR_MUTEXLOCK,
    ERR_MUTEXUNLOCK,
    ERR_MUTEXINIT,
    ERR_SEND,
    ERR_RECV
} error_type;

typedef enum {TEXT, BINARY} net_protocol;


void check_error(void*, error_type , void*);

void my_send(int, void*, int, net_protocol); 
void my_recv(int, void*, int, net_protocol);

void remove_carriage_return(char*);

#endif