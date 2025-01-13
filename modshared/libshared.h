// header guard: necessaria perché libshared.h é incluso sia da libserver.h che da server.h (che include libserver.h)
#ifndef LIBSHARED_H
#define LIBSHARED_H

#define MAX_NAME_LEN    32          // Massima lunghezza di un username
#define MAX_LINE_LEN    64          // Massima lunghezza di una riga di un file quiz (e quindi di domande e risposte)
#define MAX_ERROR_LEN   64          // Massima lunghezza di un messaggio di errore dal server

#define MAX_PATH_LEN 32             // Lunghezza massima del path relativo dei vari file 

#define SMALL_SEPARATOR "+----------------+\n"                      // separatore piccolo
#define BIG_SEPARATOR   "+----------------------------------+\n"    // separatore grande


typedef enum {  TEXT,               // identifica il text protocol, generalmente utilizzato per inviare e ricevere stringhe
                BINARY              // identifica il binary protocol, generalmente utilizzato per inviare e ricevere interi
} net_protocol; // definisce un identificatore per i protocolli di comunicazione possibili

#endif // LIBSHARED_H
