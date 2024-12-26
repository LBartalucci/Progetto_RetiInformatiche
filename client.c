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
#include "libshared/libshared.h"
#include "libshared/shared_constants.h"

int check_feedback(char *buf)
{
    if (strcmp(buf, "OK") != 0)
    {
        printf( "\n%s                                    \n"
                "+--------------------------------------+\n", buf);
        
        return -1;
    }
    else
    {
        printf( "+--------------------------------------+\n");
        return 1;
    }
}

int main(int argc, char *argv[])
{
    struct sockaddr_in server_addr;
    int client_sd, port = atoi(argv[argc - 1]);
    
    int choice;
    char buffer[1024];

    client_sd_init(&client_sd, &server_addr, port);
    connect(client_sd, (struct sockaddr *)&server_addr, sizeof(server_addr));

    printf( "+--------------------------------------+\n"
            "|      Benvenuto in Trivia Quiz!       |\n"
            "+--------------------------------------+\n"
            "1. Inizia un quiz                       \n"
            "2. Abbandona                            \n"
            "+--------------------------------------+\n");
    
    while (1)
    {
        printf( "Seleziona un'opzione: ");
                
        inputline(buffer, sizeof(buffer));
        choice = atoi(buffer);
        
        if (choice == 1 || choice == 2)
        {
            break;
        }
        
        printf( "\nOpzione non disponibile, riprova      \n"
                "+--------------------------------------+\n");
    }

    printf("+--------------------------------------+\n");
    
    if (choice == 2)
    {
        exit(EXIT_SUCCESS);
        //segnala al client
    }
    
    do {
        printf( "Inserisci il tuo nickname: ");
        inputline(buffer, MAX_NAME_LEN);
        //verifica che il nome non faccia cacare

        my_send(client_sd, buffer, strlen(buffer) + 1, TEXT);

        my_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);
    } while (check_feedback(buffer) < 0);

    
    while (1)
    {
        int i, question_count;

        my_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);    
        printf( "Temi disponibili:                       \n"
                "%s                                      \r"
                "+--------------------------------------+\n", buffer);
        
        do {
            int theme_choice;
            
            printf("Inserisci il numero del tema: ");
            scanf("%d", &theme_choice);
            clear_stdin();
            my_send(client_sd, &theme_choice, sizeof(int), BINARY);

            my_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);
        } while(check_feedback(buffer) < 0);

        my_recv(client_sd, &question_count, sizeof(int), BINARY);

        for (i = 0; i < question_count; ++i)
        {
            my_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);
            printf("Domanda: %s\n\n", buffer);

            printf("Risposta: ");
            inputline(buffer, MAX_LINE_LEN);
            my_send(client_sd, buffer, strlen(buffer) + 1, TEXT);

            if (strcmp(buffer, "show score") == 0)
            {
                my_recv(client_sd, buffer, 1024, TEXT);
                printf("%s\n", buffer);
                --i;
                continue;
            }
            
            if (strcmp(buffer, "endquiz") == 0)
            {
                //fine connessione
                exit(1);
            }
            
            my_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);
            printf("%s\n", buffer);
        }
    }
    
    return 0;
}
