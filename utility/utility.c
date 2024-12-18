#include "utility.h"

void remove_carriage_return(char* buf)
{
	char* c = strchr(buf, '\n');
	if (c != NULL) *c = '\0';
}