// header guard: necessaria perché libshared.h é incluso sia da libserver.h che da server.h (che include libserver.h)
#ifndef LIBSHARED_H
#define LIBSHARED_H

// include necassio per definire struct sockaddr_in*
#include <netinet/in.h>

#define MAX_NAME_LEN    32          // massima lunghezza di un username
#define MAX_LINE_LEN    64          // massima lunghezza di una riga di un file quiz (e quindi di domande e risposte)
#define MAX_ERROR_LEN   64          // massima lunghezza di un messaggio di errore dal server

#define SMALL_SEPARATOR "------------------\n"                      // separatore piccolo
#define BIG_SEPARATOR   "------------------------------------\n"    // separatore grande

#define SERVER_PORT         5678    // porta su cui é in ascolto il server
#define MAX_PLAYERS_WAITING 8       // massimo numero di client in attesa di essere accettati 

typedef enum {  TEXT,               // identifica il text protocol, generalmente utilizzato per inviare e ricevere stringhe
                BINARY              // identifica il binary protocol, generalmente utilizzato per inviare e ricevere interi
} net_protocol; // definisce un identificatore per i protocolli di comunicazione possibili

int client_socket_init(struct sockaddr_in*, int);
int server_socket_init(struct sockaddr_in*, size_t*);
void my_send(int, void*, int, net_protocol); 
void my_recv(int, void*, int, net_protocol); 

#endif // LIBSHARED_H
