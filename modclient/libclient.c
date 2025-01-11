#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#include "libclient.h"

void inputline(char *buf, int n)
{
    fgets(buf, n, stdin);
    size_t len = strlen(buf);
    
    if ((len > 0) && (buf[len - 1] == '\n'))
    {
        buf[len - 1] = '\0';
    }
    else
    {
        char ch;
        do {
            ch = fgetc(stdin);
        } while (ch != '\n' && ch != EOF);     
    }
}

int check_feedback(char *buf) 
{
    if (strcmp(buf, "OK") != 0) 
    {
        printf( "\n%s\n"
                BIG_SEPARATOR, buf);
        return -1;
    }

    return 1;
}


