#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

void my_send(int, void*, int);
void my_recv(int, void*, int);
