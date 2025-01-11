#include <netinet/in.h>

#define MAX_LINE_LEN 64
#define MAX_ERROR_LEN 64
#define MAX_NAME_LEN 32

#define BIG_SEPARATOR "+--------------------------------------+\n"
#define SMALL_SEPARATOR "+----------------+\n"


#define BUFFER_SIZE 1024

void client_socket_init(int *, struct sockaddr_in *, int);
void inputline(char *, int);

int check_name(char *);
int check_feedback(char *);