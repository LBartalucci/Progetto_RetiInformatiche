#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "libshared.h"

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

// Inizializza un socket server, in ascolto sulla porta specificata e all'indirizzo 127.0.0.1
// Ritorna il socket descriptor del socket creato.
int server_socket_init(struct sockaddr_in *my_addr, size_t *addr_len)
{
    int ret;

    // Creo il socket: 
    //  - AF_INET: utilizzo IPv4
    //  - SOCK_STREAM: utilizzo TCP/IP
    //  - 0: parametri default
    int sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd == -1) {
        perror("Errore nella creazione del socket");
        pthread_exit(NULL);
    }
    
    my_addr->sin_family = AF_INET;                              // imposto il tipo di indirizzo su IPv4
    my_addr->sin_port = htons(SERVER_PORT);                     // converto il numero di porta dal formato host a quello di rete
    inet_pton(AF_INET, "127.0.0.1", &my_addr->sin_addr);        // assegno l'indirizzo IP a sin_addr

    ret = bind(sd, (struct sockaddr *)my_addr, *addr_len);            // collego sd a indirizzo e porta specificati in my_addr.       
    if (ret == -1) {
        perror("Errore nella bind");
        close(sd);
        pthread_exit(NULL);
    }

    ret = listen(sd, MAX_PLAYERS_WAITING);                            // metto il socket in stato di ascolto
    if (ret == -1) {
        perror("Errore nella listen");
        close(sd);
        pthread_exit(NULL);
    }
    return sd;
}

// Invia sul socket 'socket' un buffer 'buffer' lungo 'len' byte utilizzando il protocollo 'protocol'
void my_send(int socket, void* buffer, int len, net_protocol protocol)
{
    // Ad ogni send aggiungo MSG_NOSIGNAL per evitare che questa termini il processo in caso di disconnessione del destinatario
    int ret, byte_sent = 0;
    int net_len = htonl(len);                                               // converto la dimensione in formato di rete
    
    ret = send(socket, &net_len, sizeof(net_len), MSG_NOSIGNAL);            // comunico la dimensione del messaggio successivo
    if (ret == -1) {
        perror("Errore nella send");
        close(socket);
        pthread_exit(NULL);
    }
    if (ret == 0) {
        fprintf(stderr, "Destinatario disconnesso\n");
        close(socket);
        pthread_exit(NULL);
    }

    if (protocol == TEXT)
    {                                                                   
        do {                                                                // invio una stringa: potrebbero servirmi più send
            ret = send(socket, (char*)(buffer) + byte_sent, len - byte_sent, MSG_NOSIGNAL);
            if (ret == -1) {
                perror("Errore nella send");
                close(socket);
                pthread_exit(NULL);
            }   
            if (ret == 0) {
                fprintf(stderr, "Destinatario disconnesso\n");
                close(socket);
                pthread_exit(NULL);
            }

            byte_sent += ret;
        } while (byte_sent < len);                                          // continuo a fare send fino a quando non ho inviato tutti e 'len' i byte
    }
    else if (protocol == BINARY)
    {
        ret = send(socket, (int*)buffer, sizeof(int), MSG_NOSIGNAL);                   // invio un intero: sono sicuro che non é necessaria più di una send
        if (ret == -1) {
            perror("Errore nella send");
            close(socket);
            pthread_exit(NULL);
        }
        if (ret == 0) {
            fprintf(stderr, "Destinatario disconnesso\n");
            close(socket);
            pthread_exit(NULL);
        }
    } 
}

// Riceve sul socket 'socket' un buffer 'buffer' lungo al massimo 'max_len' byte utilizzando il protocollo 'protocol'
void my_recv(int socket, void* buffer, int max_len, net_protocol protocol)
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
        fprintf(stderr, "Mittente disconnesso\n");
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
                fprintf(stderr, "Mittente disconnesso\n");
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
            fprintf(stderr, "Mittente disconnesso\n");
            close(socket);
            pthread_exit(NULL);
        } 
    }
}


