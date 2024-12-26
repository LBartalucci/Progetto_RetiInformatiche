#include "libclient.h"

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

void clear_stdin()
{
    char ch;

    do {
        ch = fgetc(stdin);
    } while (ch != '\n' && ch != EOF);   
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
        clear_stdin();    
    }
}


void client_sd_init(int *client_sd, struct sockaddr_in *server_addr, int port)
{
    *client_sd = socket(AF_INET, SOCK_STREAM, 0);

    memset(server_addr, 0, sizeof(*server_addr));
    server_addr->sin_family = AF_INET;
    server_addr->sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &server_addr->sin_addr);
}