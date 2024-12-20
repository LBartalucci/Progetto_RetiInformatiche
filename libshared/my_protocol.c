#include "my_protocol.h"

void my_send(int socket, void* buffer, int len)
{
    int byte_sent = 0;
    int ret;

    send(socket, &len, sizeof(len), 0);

    do {
        ret = send(socket, &buffer[byte_sent], len - byte_sent, 0);

        if (ret < 0) {
            // gestione errore
        }

        byte_sent += ret;
    } while (byte_sent < len);
}

void my_recv(int socket, void* buffer, int len)
{
    int msg_lenght;
    int ret, byte_read = 0;

	recv(socket, &msg_lenght, sizeof(msg_lenght), 0);
	msg_lenght = ntohl(msg_lenght);

    if (msg_lenght > len) {
        // gestione errore
    }
	
	do {
		ret = recv(socket, buffer + byte_read, len - byte_read, 0);

        if (ret < 0) {
            // gestione errore
        }

        byte_read += ret;
	} while(byte_read < len);
}
