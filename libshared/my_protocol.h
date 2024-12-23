#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

void my_send(int, char*, int); // aggiungere binary/text?
void my_recv(int, char*, int);
