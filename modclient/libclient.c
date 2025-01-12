#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#include "libclient.h"

// Legge 'n' byte di input dall'utente e li inserisce in 'buffer' rimouvendo il '\n'.
// In caso di overflow pulisce lo stdin
void inputline(char *buffer, int n)
{
    size_t len;
    fgets(buffer, n, stdin);
    len = strlen(buffer);
    
    if ((len > 0) && (buffer[len - 1] == '\n'))
    {
        buffer[len - 1] = '\0';                     // rimuove il '\n' sostituendolo con il terminatore di stringa
    }
    else
    {
        // l'utente ha scritto più di 'n' caratteri: tolgo quelli in eccesso dallo stdin
        char ch;
        do {
            ch = fgetc(stdin);                      // prelevo un carattere alla volta                 
        } while (ch != '\n' && ch != EOF);          // continuo a prelevare fino al '\n' dell'utente o al byte di End Of File
    }
}

// Controlla un feedback ricevuto dal server. 
// Ritorna 1 se questo é positivo o -1, stampando il messaggio, se é negativo.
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


