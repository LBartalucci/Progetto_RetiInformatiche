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

int client_socket;
char buffer [BUFFER_SIZE];

void start_quiz() 
{
    int question_count, i = 0;

    my_recv(client_socket, &question_count, sizeof(int), BINARY);

    printf(BIG_SEPARATOR);

    while (i < question_count) 
    {
        my_recv(client_socket, buffer, BUFFER_SIZE, TEXT);
        
        printf(" Domanda: %s\n\n Risposta: ", buffer);
        inputline(buffer, BUFFER_SIZE);

        my_send(client_socket, buffer, strlen(buffer) + 1, TEXT);

        if (strcmp(buffer, "show score") == 0) 
        {
            my_recv(client_socket, buffer, BUFFER_SIZE, TEXT);
            printf( SMALL_SEPARATOR
                    "%s\n"
                    SMALL_SEPARATOR, buffer);
            
        
            continue;
        }

        if (strcmp(buffer, "endquiz") == 0) 
        {
            exit(EXIT_SUCCESS);
        }

        my_recv(client_socket, buffer, BUFFER_SIZE, TEXT);
        printf("\n%s\n", buffer);

        ++i;
        if (i != question_count)
        {
            printf(SMALL_SEPARATOR);
        }
    }
}

int main(int argc, char *argv[])
{
    struct sockaddr_in server_addr;
    int port;

    port = atoi(argv[argc - 1]);
    client_socket_init(&client_socket, &server_addr, port);

    connect(client_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));

    printf( BIG_SEPARATOR
            "        Benvenuto in Trivia Quiz!       \n"
            BIG_SEPARATOR
            " Menù:\n"
            " 1. Inizia un quiz\n"
            " 2. Abbandona\n"
            BIG_SEPARATOR);
    
    while (1)
    {
        int choice;
        
        printf( " Seleziona un'opzione: ");
        inputline(buffer, BUFFER_SIZE);
        
        choice = atoi(buffer);
        
        if (choice == 2 )
        {
            exit(EXIT_SUCCESS);
        } else if (choice == 1)
        {
            break;
        }

        printf( "\n Opzione non disponibile, riprova\n" 
                BIG_SEPARATOR);
    }

    printf(BIG_SEPARATOR);
    
    do {
        do {
            printf( " Inserisci il tuo nickname: ");
            inputline(buffer, MAX_NAME_LEN);
            
        } while (check_name(buffer) < 0);

        my_send(client_socket, buffer, strlen(buffer) + 1, TEXT);
        my_recv(client_socket, buffer, MAX_LINE_LEN, TEXT);
    } while (check_feedback(buffer) < 0);

    
    while (1)
    {
        my_recv(client_socket, buffer, MAX_LINE_LEN, TEXT);   

        if (strcmp(buffer, " ") == 0)
        {
            printf( BIG_SEPARATOR
                    "Temi esauriti, arrivederci!\n"
                    BIG_SEPARATOR);
            break;
        }

        printf( BIG_SEPARATOR
                " Temi disponibili:\n"
                "%s\r"
                BIG_SEPARATOR, buffer   );
        
        do {
            int theme_choice;
            printf(" Inserisci il numero del tema: ");
            inputline(buffer, BUFFER_SIZE);
            
            theme_choice = atoi(buffer);
            
            my_send(client_socket, &theme_choice, sizeof(int), BINARY);
            my_recv(client_socket, buffer, MAX_LINE_LEN, TEXT);
        } while(check_feedback(buffer) < 0);

        start_quiz();
        system("clear");
    }
   
    return 0;
}
