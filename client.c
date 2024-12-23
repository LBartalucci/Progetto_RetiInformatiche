#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <ctype.h>
#include "my_protocol.h"
#include "shared_constants.h"

void display_menu()
{
    printf( "--------------------------\n"
            "Benvenuto nel Trivia Quiz!\n"
            "1. Partecipare a un quiz  \n"
            "2. Uscire                 \n"
            "--------------------------\n"
            "Seleziona un'opzione:       " );
}

void print_received_message(char *buffer)
{
    printf("%s\n", buffer);
}

int inputline(char *buf, int n)
{
    if (fgets(buf, n, stdin))
    {
        size_t len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n')
        {
            buf[len - 1] = '\0';
            return 0;
        }
        else
        {
            int ch;
            do
            {
                ch = fgetc(stdin);
            } while (ch != '\n' && ch != EOF);
            return 0;
        }
    }
    return -1;
}

int client_socket_init(int *client_socket, struct sockaddr_in *server_addr, int port)
{
    *client_socket = socket(AF_INET, SOCK_STREAM, 0);

    memset(server_addr, 0, sizeof(*server_addr));
    server_addr->sin_family = AF_INET;
    server_addr->sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &server_addr->sin_addr);

    return 0;
}

int main(int argc, char *argv[])
{
    int client_socket;
    struct sockaddr_in server_addr;
    char buffer[MAX_LINE_LEN];
    int port;
    int choice;

    port = atoi(argv[1]);

    // Inizializzazione del socket
    client_socket_init(&client_socket, &server_addr, port);

    // Connessione al server
    connect(client_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));

    printf("Connesso al server su 127.0.0.1:%d\n", port);

    do
    {
        display_menu();
        inputline(buffer, sizeof(buffer));
        choice = atoi(buffer);

        if (choice != 1 && choice != 2)
        {
            printf("Errore: Opzione non valida. Riprova.\n");
        }
    } while (choice != 1 && choice != 2);

    if (choice == 2)
    {
        printf("Uscita dal gioco. Grazie per aver giocato!\n");
    }
    else if (choice == 1)
    {
        // Gestione del nickname
        while (1)
        {
            // Ricezione richiesta nickname
            my_recv(client_socket, buffer, MAX_LINE_LEN);
            printf("%s\n", buffer);

            // Invio nickname
            printf("Inserisci il tuo nickname: ");
            inputline(buffer, MAX_LINE_LEN);
            my_send(client_socket, buffer, strlen(buffer) + 1);

            // Ricezione conferma o richiesta di reinserimento
            my_recv(client_socket, buffer, MAX_LINE_LEN);
            if (strcmp(buffer, "Username non disponibile, riprova") == 0)
            {
                printf("Errore: %s\n", buffer);
            }
            else
            {
                printf("%s\n", buffer);
                break;
            }
        }

        // Gestione della scelta del tema
        while (1)
        {
            // Ricezione temi disponibili
            my_recv(client_socket, buffer, MAX_LINE_LEN);
            printf("%s\n", buffer);

            // Invio scelta tema
            printf("Inserisci il numero del tema: ");
            inputline(buffer, MAX_LINE_LEN);
            my_send(client_socket, buffer, strlen(buffer) + 1);

            // Ricezione conferma o richiesta di reinserimento
            my_recv(client_socket, buffer, MAX_LINE_LEN);
            if (strcmp(buffer, "Tema non disponibile, riprova") == 0)
            {
                printf("Errore: %s\n", buffer);
            }
            else
            {
                printf("%s\n", buffer);
                break;
            }
        }

        // Gestione del quiz
        while (1)
        {
            // Ricezione domanda
            my_recv(client_socket, buffer, MAX_LINE_LEN);

            printf("Domanda: %s\n", buffer);

            // Risposta alla domanda
            printf("Risposta: ");
            inputline(buffer, MAX_LINE_LEN);
            my_send(client_socket, buffer, strlen(buffer) + 1);

            // Ricezione feedback
            my_recv(client_socket, buffer, MAX_LINE_LEN);
            printf("%s\n", buffer);

            // Controllo se il client vuole vedere la classifica o terminare
            printf("Digita 'show score' per vedere la classifica o 'endquiz' per terminare: ");
            inputline(buffer, MAX_LINE_LEN);
            my_send(client_socket, buffer, strlen(buffer) + 1);

            if (strcmp(buffer, "endquiz") == 0)
            {
                printf("Hai scelto di terminare il quiz.\n");
                break;
            }
            else if (strcmp(buffer, "show score") == 0)
            {
                my_recv(client_socket, buffer, MAX_LINE_LEN);
                printf("Classifica:\n%s\n", buffer);
            }
        }
    }

    printf("Connessione chiusa. Arrivederci!\n");
    return 0;
}
