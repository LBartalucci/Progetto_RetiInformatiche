#ifndef LIBCLT_H
#define LIBCLT_H

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "libclient.h"
#include "../libshared/shared_constants.h"


void client_socket_init(int *client_sd, struct sockaddr_in *server_addr, int port)
{
    *client_sd = socket(AF_INET, SOCK_STREAM, 0);

    memset(server_addr, 0, sizeof(*server_addr));
    server_addr->sin_family = AF_INET;
    server_addr->sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &server_addr->sin_addr);
}

void inputline(char *buf, int n)
{
    fgets(buf, n, stdin);
    size_t len = strlen(buf);
    
    if ((len > 0) && (buf[len - 1] == '\n'))
    {
        buf[len - 1] = '\0';
    }
    else
    {
        char ch;
        do {
            ch = fgetc(stdin);
        } while (ch != '\n' && ch != EOF);     
    }
}

int check_name(char* name)
{
    int i = 0;
    if ((*name == '\0')) 
    {
        return -1; 
    }
    
    for (i = 0; name[i] != '\0'; ++i)
    {
        if(name[i] == ' ')
        {
            printf("\n Username non validio, riprova\n"
                    BIG_SEPARATOR);
            return -1;
        }
    }

    return 1;
}

int check_feedback(char *buf) 
{
    if (strcmp(buf, "OK") != 0) 
    {
        printf( "\n%s\n"
                BIG_SEPARATOR, buf);
        return -1;
    }
    
    printf(BIG_SEPARATOR);
    return 1;
}

#endif