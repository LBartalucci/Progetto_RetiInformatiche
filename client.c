#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "libshared/my_protocol.h"
#include "libshared/utils.h"

#define PORT 5678

int main()///argomenti
{
    struct sockaddr_in sv_addr;
	int sd, ret;
	char buffer[64] = {0};

	sd = socket(AF_INET, SOCK_STREAM, 0);

	memset(&sv_addr, 0, sizeof(sv_addr));
	sv_addr.sin_family = AF_INET;
	sv_addr.sin_port = htons(PORT);
	inet_pton(AF_INET, "127.0.0.1", &sv_addr.sin_addr);

	ret = connect(sd, (struct sockaddr*)&sv_addr, sizeof(sv_addr));

    while (1)
    {
        fgets(buffer, 64, stdin);
        printf("%s\n", buffer);
        remove_carriage_return(buffer);
        my_send(sd, buffer, strlen(buffer) + 1);
        fflush(stdin);
        int a;
        scanf("%s", &a);
        printf("%d\n", a);
        my_send(sd, buffer, strlen(buffer) + 1);

    }

	return 0;
}