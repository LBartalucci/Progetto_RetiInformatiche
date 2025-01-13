// include la libreria condivisa
#include "../modshared/libshared.h"

// Numero di quiz presenti: aggiungendo un nuovo file quiz nella cartella quiz/
// e incrementando questa constante si aggiunge un quiz al gioco
#define QUIZ_COUNT 4            

// Numero di domande (e quindi di risposte) per ogni quiz: nella mia implementazione 
// ogni quiz contiene lo stesso numero di domande
#define QUESTION_COUNT 5 

// Lunghezza massima del path relativo dei vari file quiz
#define MAX_PATH_LEN 32        

// Porta su cui é in ascolto il server
#define SERVER_PORT         5678    

// Massimo numero di client in attesa di essere accettati 
#define MAX_PLAYERS_WAITING 8       

typedef enum {  QUIZ_NEW,                                   // Il player non ha ancora iniziato quel quiz
                QUIZ_ACTIVE,                                // Il player sta facendo quel quiz
                QUIZ_DONE,                                  // Il player ha completato quel quiz
                QUIZ_ANY                                    // Serve per includere ogni stato possibile 
} qstate;      // descrive gli stati che un quiz può assumere rispetto a un player

typedef struct {
    char    theme       [MAX_LINE_LEN];                     // Nome del tema del quiz         
    char    questions   [QUESTION_COUNT] [MAX_LINE_LEN];    // Domande del quiz 
    char    answers     [QUESTION_COUNT] [MAX_LINE_LEN];    // Risposte del quiz
} quiz;        // mantiene in dei buffer le informazioni presenti nei file quiz

typedef struct {
    qstate  state;                                          // Stato del quiz rispetto al player
    int     score;                                          // Punteggio del player
} des_quiz;    // descrittore di quiz: mantiene, per un player, le informazioni su un quiz

typedef struct player {
    char            name        [MAX_NAME_LEN];             // Username
    des_quiz        quiz_infos  [QUIZ_COUNT];               // Array di descrittori di quiz 
    struct player*  next;                                   // Puntatore al prossimo player
} player;      // mantiene le informazioni di un giocatore


int server_socket_init(struct sockaddr_in*, size_t*);

void trivia_init();                                         

player* player_create(char*);                               
player* player_login(char*);
void player_start_quiz(player*, int);
void player_stop_quiz(player*, int);
void player_update_score(player*, int, int);
void player_logout(char *name);

void quiz_load(quiz*, const char*);
char* quiz_fetch_question(int, int);
char* quiz_fetch_answer(int, int);

char* quiz_filter_by_state(player*, qstate);
char* player_filter_by_state(int, qstate);
char* player_generate_scoreboard(int);

void refresh_screen();

void sv_send(int, void*, int, net_protocol, player*); 
void sv_recv(int, void*, int, net_protocol, player*); 





