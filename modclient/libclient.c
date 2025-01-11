#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#include "libclient.h"

void inputline(char *buffer, int n)
{
    size_t len;
    fgets(buffer, n, stdin);
    len = strlen(buffer);
    
    if ((len > 0) && (buffer[len - 1] == '\n'))
    {
        buffer[len - 1] = '\0';
    }
    else
    {
        char ch;
        do {
            ch = fgetc(stdin);
        } while (ch != '\n' && ch != EOF);     
    }
}

int check_feedback(char *buffer) 
{
    if (strcmp(buffer, "OK") == 0) 
    {
        return 1;
    }
    printf( "\n%s\n"
            SMALL_SEPARATOR, buffer);
    return -1;
}


