#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>

// il client include la sua libreria e quella condivisa
#include "modclient/libclient.h"
#include "modshared/libshared.h"

int client_sd;              // socket per comunicare con il server
int theme_count;            // numero di quiz (non noto a priori)
char buffer [BUFFER_SIZE];  // buffer generico per la comunicazione

void start_quiz();          // implementa la gestione di domande e risposte di un tema

int main(int argc, char *argv[])
{
    struct sockaddr_in server_addr;
    int port;               
    
    if (argc != 2)          // controllo eventuali errori nell'avvio del programma
    {
        printf("Argomenti errarti\n");
        exit(EXIT_FAILURE);
    }

    printf( "            Trivia Quiz            \n"
            BIG_SEPARATOR
            "Menù:\n"
            "1 - Comincia una sessione di Trivia\n"
            "2 - Esci\n"
            BIG_SEPARATOR);
    
    while (1)                                               // continuo a chiedere fino a quando non dà un scelta valida
    {
        int choice;                                         // scelta del client
        printf("Seleziona un'opzione: ");
        inputline(buffer, BUFFER_SIZE);
        choice = atoi(buffer);                              // converto da stringa a intero
        
        if (choice == 1)
        {
            break;                          
        } else if (choice == 2)
        {
            exit(EXIT_SUCCESS);                             // termino il programma
        }
        printf( "\nOpzione non disponibile, riprova\n"      // scelta non valida, rifaccio la domanda
                SMALL_SEPARATOR);
    }

    port = atoi(argv[argc - 1]);                            // ottengo la porta scelta dal client all'avvio
    client_sd = client_socket_init(&server_addr, port);     // inizializzo il socket

    connect(client_sd, (struct sockaddr *)&server_addr, sizeof(server_addr));   // connetto il client al server
    printf(BIG_SEPARATOR);

    do {
        printf( "Inserisci il tuo nickname: ");
        inputline(buffer, MAX_NAME_LEN);

        my_send(client_sd, buffer, strlen(buffer) + 1, TEXT);   // comunico il nickname scelto al server
        my_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);         // attendo approvazione dal server
    } while (check_feedback(buffer) < 0);                       // continuo a chiedere l'username fino all'ok del server
    
    my_recv(client_sd, &theme_count, sizeof(int), BINARY);      // ricevo dal server il numero di temi disponibili

    while (1)
    {
        my_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);         // ricevo dal server i temi disponibili

        if (strcmp(buffer, "TEMI ESAURITI") == 0)               // non ci sono temi disponibili: termino il programma
        {
            printf( "Temi esauriti\n");
            break;
        }

        printf( BIG_SEPARATOR                                   // stampo i temi disponibili
                "Temi disponibili:\n"
                "%s\r"
                BIG_SEPARATOR, buffer);
        
        do {
            int theme_choice;                                   // tema scelto dall'utente
            printf("Inserisci il numero del tema: ");
            inputline(buffer, BUFFER_SIZE);
            theme_choice = atoi(buffer);                        //converto da stringa a intero
            
            my_send(client_sd, &theme_choice, sizeof(int), BINARY);     // comunico il tema scelto  
            my_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);             // aspetto l'approvazione del server
        } while(check_feedback(buffer) < 0);                            // continuo a chiedere il tema fino all'ok del server

        printf(BIG_SEPARATOR);
        start_quiz();                     // ho il tema: inizio il quiz
        printf(BIG_SEPARATOR);
        system("clear");
    }
   
    return 0;
}

void start_quiz(){
    int question_count, i = 0;
    my_recv(client_sd, &question_count, sizeof(int), BINARY);    // ricevo dal server le domande previste per questo tema

    while (i < question_count) 
    {
        my_recv(client_sd, buffer, BUFFER_SIZE, TEXT);           // ricevo la domanda
        printf("Domanda: %s\n\nRisposta: ", buffer);
        inputline(buffer, BUFFER_SIZE);                          // ottengo la risposta dell'utente

        my_send(client_sd, buffer, strlen(buffer) + 1, TEXT);    // invio la risposta al server
        if (strcmp(buffer, "show score") == 0)                   // gestisco il comando show score   
        {
            int j;
            printf(SMALL_SEPARATOR);
            for (j = 0; j < theme_count; ++j)                    // ricevo le classifiche per ogni tema e le stampo
            {
                my_recv(client_sd, buffer, BUFFER_SIZE, TEXT);
                printf( "%s\n", buffer);
            }
            printf(SMALL_SEPARATOR);
            continue;                                            // non incremento i in modo da ricevere ancora la stessa domanda
        }

        if (strcmp(buffer, "endquiz") == 0)                      // gestisco il comando endquiz: disconnetto il client
        {
            //disconnetti
            exit(EXIT_SUCCESS);                                  // termino il programma
        }

        my_recv(client_sd, buffer, BUFFER_SIZE, TEXT);           // ricevo feedback sulla risposta del client
        printf("\n%s\n", buffer);                                // stampo il feedback

        ++i;                                                     // passo alla domanda successiva
        if (i != question_count)
        {
            printf(SMALL_SEPARATOR);
        }
    }
}