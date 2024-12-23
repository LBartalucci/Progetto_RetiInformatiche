#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>


#include "libclient/libclient.h"
#include "libclient/client_constants.h"
#include "libshared/my_protocol.h"
#include "libshared/shared_constants.h"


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

void client_sd_init(int *client_sd, struct sockaddr_in *server_addr, int port)
{
    *client_sd = socket(AF_INET, SOCK_STREAM, 0);

    memset(server_addr, 0, sizeof(*server_addr));
    server_addr->sin_family = AF_INET;
    server_addr->sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &server_addr->sin_addr);
}

int main(int argc, char *argv[])
{
    struct sockaddr_in server_addr;
    int client_sd, port = atoi(argv[1]);
    
    int choice;
    char buffer[MAX_LINE_LEN];

    client_sd_init(&client_sd, &server_addr, port);
    connect(client_sd, (struct sockaddr *)&server_addr, sizeof(server_addr));

    printf( "+--------------------------------------+\n"
            "|      Benvenuto in Trivia Quiz!       |\n"
            "+--------------------------------------+\n"
            "1. Inizia un quiz                       \n"
            "2. Abbandona                            \n");
    
    while (1)
    {
        printf( "+--------------------------------------+\n"
                "Seleziona un'opzione: "                    );
                
        inputline(buffer, sizeof(buffer));
        choice = atoi(buffer);
        
        if (choice == 1 || choice == 2)
        {
            break;
        }
        
        printf( "\nOpzione non valida, riprova\n");
    }

    printf( "+--------------------------------------+\n");
    
    if (choice == 2)
    {
        //esci dal gioco
    }
    else 
    {
        while (1)
        {
            printf( "Inserisci il tuo nickname: ");
            inputline(buffer, MAX_NAME_LEN);
            //verifica che il nome non faccia cacare

            my_send(client_sd, buffer, strlen(buffer) + 1);

            my_recv(client_sd, buffer, MAX_LINE_LEN);
            if (strcmp(buffer, "NON DISPONIBILE") == 0)
            {
                printf( "\nUsername non disponibile, riprova    \n"
                        "+--------------------------------------+\n");
            }
            else
            {
                break;
            }
        }

        printf("+--------------------------------------+\n");

        while (1)
        {
            printf("%s\n", buffer);

            printf("Inserisci il numero del tema: ");
            inputline(buffer, MAX_LINE_LEN);
            my_send(client_sd, buffer, strlen(buffer) + 1);

            my_recv(client_sd, buffer, MAX_LINE_LEN);
            if (strcmp(buffer, "NON DISPONIBILE") == 0)
            {
                printf( "\nTema non disponibile, riprova        \n"
                        "+--------------------------------------+\n");
            }
            else
            {
                break;
            }
        }

        printf("+--------------------------------------+\n");

        while (1)
        {
            // Ricezione domanda
            my_recv(client_sd, buffer, MAX_LINE_LEN);

            printf("Domanda: %s\n", buffer);

            // Risposta alla domanda
            printf("Risposta: ");
            inputline(buffer, MAX_LINE_LEN);
            my_send(client_sd, buffer, strlen(buffer) + 1);

            // Ricezione feedback
            my_recv(client_sd, buffer, MAX_LINE_LEN);
            printf("%s\n", buffer);

            // Controllo se il client vuole vedere la classifica o terminare
            printf("Digita 'show score' per vedere la classifica o 'endquiz' per terminare: ");
            inputline(buffer, MAX_LINE_LEN);
            my_send(client_sd, buffer, strlen(buffer) + 1);

            if (strcmp(buffer, "endquiz") == 0)
            {
                printf("Hai scelto di terminare il quiz.\n");
                break;
            }
            else if (strcmp(buffer, "show score") == 0)
            {
                my_recv(client_sd, buffer, MAX_LINE_LEN);
                printf("Classifica:\n%s\n", buffer);
            }
        }
    }

    printf("Connessione chiusa. Arrivederci!\n");
    return 0;
}
