#include <netinet/in.h>


void client_socket_init(int *, struct sockaddr_in *, int);
void inputline(char *, int);

int check_name(char *);
int check_feedback(char *);