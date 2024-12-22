#include "utils.h"

/*
void check_errors(void *ret, error_code code) 
{
    switch (code) {
        case SOCKET:
            break;
        case BIND:
            break;
        case LISTEN:
            break;
        case ACCEPT:
            break;
		case SEND:
            break;
		case RECV:
            break;
		case SPRINTF:
            break;
		case MALLOC:
            break;
		case MUTEX_INIT:
            break;
		case PTHREAD_CREATE:
            break;
            case FILE_OPEN:
            break;
	}
}
*/
void remove_carriage_return(char str[])
{ 
	char* c = strchr(str, '\n');
	if (c != NULL) {
		*c = '\0';
	}
}
