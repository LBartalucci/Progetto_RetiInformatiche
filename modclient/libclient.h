// include la libreria condivisa, di cui utilizza solo le costanti
#include "../modshared/libshared.h"

#define BUFFER_SIZE 1024                            // dimensione del buffer del client  

void inputline(char*, int);
int check_feedback(char*);

int client_socket_init(struct sockaddr_in*, int);

void cl_send(int, void*, int, net_protocol); 
void cl_recv(int, void*, int, net_protocol); 