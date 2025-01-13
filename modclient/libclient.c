#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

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


// Inizializza un socket client, configurandolo per la comunicazione TCP/IP sulla porta specificata e all'indirizzo 127.0.0.1
// Ritorna il socket descriptor del socket creato.
int client_socket_init(struct sockaddr_in *server_addr, int port)
{
    // Creo il socket: 
    //  - AF_INET: utilizzo IPv4
    //  - SOCK_STREAM: utilizzo TCP/IP
    //  - 0: parametri default
    int sd = socket(AF_INET, SOCK_STREAM, 0);                   
    if (sd == -1) {
        perror("Errore nella creazione del socket");
        pthread_exit(NULL);
    }

    memset(server_addr, 0, sizeof(*server_addr));
    server_addr->sin_family = AF_INET;                          // imposto il tipo di indirizzo su IPv4
    server_addr->sin_port = htons(port);                        // converto il numero di porta dal formato host a quello di rete
    inet_pton(AF_INET, "127.0.0.1", &server_addr->sin_addr);    // assegno l'indirizzo IP a sin_addr

    return sd;
}

// Invia sul socket 'socket' un buffer 'buffer' lungo 'len' byte utilizzando il protocollo 'protocol'
void cl_send(int socket, void* buffer, int len, net_protocol protocol)
{
    // Ad ogni send aggiungo MSG_NOSIGNAL per evitare che questa termini il processo in caso di disconnessione del destinatario
    int ret, byte_sent = 0;
    int net_len = htonl(len);                                               // converto la dimensione in formato di rete
    
    ret = send(socket, &net_len, sizeof(net_len), MSG_NOSIGNAL);            // comunico la dimensione del messaggio successivo
    if (ret == -1) {
        perror("Errore nella send (probabile server disconnesso)");
        close(socket);
        pthread_exit(NULL);
    }

    if (protocol == TEXT)
    {                                                                   
        do {                                                                // invio una stringa: potrebbero servirmi più send
            ret = send(socket, (char*)(buffer) + byte_sent, len - byte_sent, MSG_NOSIGNAL);
            if (ret == -1) {
                perror("Errore nella send (probabile server disconnesso)");
                close(socket);
                pthread_exit(NULL);
            }   

            byte_sent += ret;
        } while (byte_sent < len);                                          // continuo a fare send fino a quando non ho inviato tutti e 'len' i byte
    }
    else if (protocol == BINARY)
    {
        ret = send(socket, (int*)buffer, sizeof(int), MSG_NOSIGNAL);        // invio un intero: sono sicuro che non é necessaria più di una send
        if (ret == -1) {
            perror("Errore nella send (probabile server disconnesso)");
            close(socket);
            pthread_exit(NULL);
        } 
    } 
}

// Riceve sul socket 'socket' un buffer 'buffer' lungo al massimo 'max_len' byte utilizzando il protocollo 'protocol'
void cl_recv(int socket, void* buffer, int max_len, net_protocol protocol)
{
    int msg_len;
    int ret, byte_read = 0;

	ret = recv(socket, &msg_len, sizeof(msg_len), 0);                       // ricevo la dimesione del messaggio successivo
    if (ret == -1) {
        perror("Errore nella recv");
        close(socket);
        pthread_exit(NULL);
    }
    if (ret == 0) {
        fprintf(stderr, "Server disconnesso\n");
        close(socket);
        pthread_exit(NULL);
    }
    
    msg_len = ntohl(msg_len);                                               // converto la dimesione a formato host
    
    // Non gestisco il caso di errore msg_len > max_len: sono sicuro 
    // che il buffer sarà correttamente dimensionato ad ogni chiamata

    if (protocol == TEXT)
    {
        do {                                                                // ricevo una stringa: potrebbero servirmi più recv
		    ret = recv(socket, (char*)(buffer) + byte_read, msg_len - byte_read, 0);
            if (ret == -1) {
                perror("Errore nella recv");
                close(socket);
                pthread_exit(NULL);
            }
            if (ret == 0) {
                fprintf(stderr, "Server disconnesso\n");
                close(socket);
                pthread_exit(NULL);
            }       
            
            byte_read += ret;
	    } while(byte_read < msg_len);                                       // continuo a fare recv fino a quando non ho ricevuto tutti e 'msg_len' i byte
    }
    else if (protocol == BINARY)
    {
        ret = recv(socket, (int*)buffer, sizeof(int), 0);                   // ricevo un intero: sono sicuro che non é necessaria più di una recv
        if (ret == -1) {
            perror("Errore nella recv");
            close(socket);
            pthread_exit(NULL);
        }
        if (ret == 0) {
            fprintf(stderr, "Server disconnesso\n");
            close(socket);
            pthread_exit(NULL);
        } 
    }
}


