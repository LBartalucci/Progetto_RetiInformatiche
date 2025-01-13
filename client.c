#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>

// il client include la sua libreria e quella condivisa
#include "modclient/libclient.h"
#include "modshared/libshared.h"


int     client_sd;              // Socket per la comunicazione client - server
int     theme_count;            // Numero di quiz (non noto a priori)
char    buffer [BUFFER_SIZE];   // Buffer generico per la comunicazione

int     port;                   // Porta sulla quale si connette il client

void start_quiz();              // Implementa la gestione di domande e risposte di un tema

int main(int argc, char *argv[])
{
    struct sockaddr_in server_addr;
    int ret;                                           
    
    system("clear");

    // controllo che l'utente abbia messo tutti gli argomenti e nel caso termino il programma
    if (argc != 2)          
    {
        printf("Argomenti errarti\n");
        exit(EXIT_FAILURE);
    }

    printf( BIG_SEPARATOR
            "|           Trivia Quiz            |\n"
            BIG_SEPARATOR
            "Menù:                               \n"
            "1 - Comincia una sessione di Trivia \n"
            "2 - Esci                            \n"
            BIG_SEPARATOR);
    
    // chiedo all'utente di scegliere un opzione fino a quando non ne inserisce una valida
    while (1)                                               
    {
        int choice;                         // scelta dell'utente                    
        printf("Seleziona un'opzione: ");
        inputline(buffer, BUFFER_SIZE);
        choice = atoi(buffer);              // converto da stringa a intero                  
        
        if (choice == 1)
        {
            break;                          // opzione 1: andiamo avanti        
        } else if (choice == 2)
        {
            exit(EXIT_SUCCESS);             // opzione 2: termino il programma
        }
        printf( "\nOpzione non disponibile, riprova\n"      // opzione non valida: rifaccio la domanda
                SMALL_SEPARATOR);
    }

    port = atoi(argv[argc - 1]);                        // ottengo la porta scelta dal client all'avvio
    client_sd = client_socket_init(&server_addr, port); // inizializzo il socket 

    // connetto il client al server: adesso possono comunicare
    ret = connect(client_sd, (struct sockaddr *)&server_addr, sizeof(server_addr));   
    if (ret == -1) {
        perror("Errore nella connect");
        close(client_sd);
        exit(EXIT_FAILURE);
    }
    printf(BIG_SEPARATOR);

    // chiedo all'utente di scegliere un username fino a quando il server non dà l'ok
    do {
        printf("Inserisci il tuo nickname: ");
        inputline(buffer, MAX_NAME_LEN);

        cl_send(client_sd, buffer, strlen(buffer) + 1, TEXT);   // comunico il nickname scelto dall'utente
        cl_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);         // attendo un feedback dal server
    } while (check_feedback(buffer) < 0);                       // controllo di avere l'ok del server
    
    // login completato: il server comunica quanti temi disponibili ho 
    cl_recv(client_sd, &theme_count, sizeof(int), BINARY);      

    // ciclicamente: ricevo i temi disponibili, l'utente ne sceglie uno, l'utente ci gioca
    while (1)
    {
        cl_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);     // ricevo i temi disponibili

        // il server comunica che ho esaurito i temi: termino il programma
        if (strcmp(buffer, "TEMI ESAURITI") == 0)          
        {
            printf( "Temi esauriti\n");
            close(client_sd);
            exit(EXIT_SUCCESS);
        }

        printf( BIG_SEPARATOR                               // stampo i temi disponibili
                "Temi disponibili:\n"
                "%s\r"
                BIG_SEPARATOR, buffer);
        
        // chiedo all'utente di scegliere un tema fino a quando il server non dà l'ok
        do {
            int theme_choice;                               // tema scelto dall'utente
            printf("Inserisci il numero del tema: ");
            inputline(buffer, BUFFER_SIZE);
            theme_choice = atoi(buffer);                    //converto da stringa a intero
            
            cl_send(client_sd, &theme_choice, sizeof(int), BINARY);     // comunico il tema scelto  
            cl_recv(client_sd, buffer, MAX_LINE_LEN, TEXT);             // attendo un feedback dal server
        } while(check_feedback(buffer) < 0);                            // controllo di avere l'ok del server

        printf(BIG_SEPARATOR);
        
        // ho il tema a cui l'utente vuole giocare: iniziamo il quiz
        start_quiz();                     
        printf(BIG_SEPARATOR);

        // aspetto un secondo per dare modo all'utente di vedere l'esito dell'ultima domanda
        sleep(1);

        // pulisco il terminale
        system("clear");
    }

    close(client_sd);
    return 0;
}


void start_quiz(){
    int question_count, ret, i = 0;

    // il server comunica il numero di domande previste da questo tema
    cl_recv(client_sd, &question_count, sizeof(int), BINARY);    

    while (i < question_count) 
    {
        cl_recv(client_sd, buffer, BUFFER_SIZE, TEXT);          // ricevo la domanda numero 'i' dal server
        printf("Domanda %d: %s\n\nRisposta: ", i + 1, buffer);
        inputline(buffer, BUFFER_SIZE);                         // chiedo all'utente la sua risposta

        // invio al server la risposta dell'utente 
        cl_send(client_sd, buffer, strlen(buffer) + 1, TEXT);   
        
        // l'utente ha digitato show score: il server lo sà e mi comunica le classifiche
        if (strcmp(buffer, "show score") == 0)                     
        {
            int j;
            printf(SMALL_SEPARATOR);
            for (j = 0; j < theme_count; ++j)                  // ricevo, per ogni tema, la sua classifica  
            {
                cl_recv(client_sd, buffer, BUFFER_SIZE, TEXT);  
                printf( "%s\n", buffer);
            }
            printf(SMALL_SEPARATOR);

            // Visto che l'utente non ha risposto alla domanda ma ha inserito un comando
            // client e server non incrementano il contatore (i): in questo modo dopo 
            // le classifiche il server rimanderà al client la stessa domanda e l'utente potrà rispondere.
            continue;                                            
        }

        // Il client ha digitato endquiz:
        //  - chiudo questo socket
        //  - riavvio un nuovo client
        if (strcmp(buffer, "endquiz") == 0)                      
        {
            char port_arg[16];                       // Buffer contenente il numero di porta scritto come stringa
            close(client_sd);                        // chiudo questo socket
            
            ret = sprintf(port_arg, "%d", port);     // riempio il buffer creando la stringa con il numero di porta
            if (ret <= 0) {
                fprintf(stderr, "Errore nella funzione sprintf\n");
                exit(EXIT_FAILURE);
            }

            // Avvio un nuovo client passandogli come argomento 
            // la porta utilizzata da quello precendete.
            execl("./client", "./client", port_arg, NULL);                     

            perror("Errore nella execl");       // Se sono arrivato qua c'è stato qualche errore
            exit(EXIT_FAILURE);                                                
        }

        cl_recv(client_sd, buffer, BUFFER_SIZE, TEXT);         // ricevo l'esito della risposta del client
        printf("\n%s\n", buffer);                               

        ++i;                                                   // passo alla domanda successiva                                                  
        if (i != question_count)
        {
            printf(SMALL_SEPARATOR);                           // stampo un separatore tra domanda e domanda
        }
    }
}