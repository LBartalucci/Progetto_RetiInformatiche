#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "libserver.h"

extern player          *online_players;                     // Lista giocatori online
extern int             *online_players_count;               // Contatore giocatori online
extern player          *offline_players;                    // Lista giocatori offline
extern pthread_mutex_t player_list_mutex;                   // Mutex per accesso alle due liste e al contatore

extern quiz            quizzes[QUIZ_COUNT];                 // Array di quiz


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

// Inzializza le due liste, il mutex, e l'array di quiz
void trivia_init()
{
	int i, ret;
    
    offline_players = NULL;
    online_players = NULL;
    online_players_count = (int *)malloc(sizeof(int));      // contatore allocato nell'heap in modo che sia condiviso
    if (online_players_count == NULL) {
        fprintf(stderr, "Errore nell'allocazione della memoria dinamica\n");
        exit(EXIT_FAILURE);
    }
    
    *online_players_count = 0;                          

    ret = pthread_mutex_init(&player_list_mutex, NULL);           // mutex inizializzato con attributi di default: parte da 1
    if (ret != 0) {
        fprintf(stderr, "Errore nell'inizializzazione del mutex\n");
        exit(EXIT_FAILURE);
    }

    for (i = 0; i < QUIZ_COUNT; ++i) 
	{
        char file_path[MAX_PATH_LEN];
        	
        ret = sprintf(file_path, "./quiz/quiz%d.txt", i);         // costruisco il path del file 
        if (ret <= 0) {
            fprintf(stderr, "Errore nella funzione sprintf\n");
            exit(EXIT_FAILURE);
        }

        quiz_load(&quizzes[i], file_path);                        // carico tema, domande e risposte da quel file
    }
}


// Crea un player con nome 'name' (se disponibile) e lo inserisce in online_players. Ritorna un puntatore al player
player *player_create(char *name)
{
    int ret;
    player *curr, *prev;                            // Puntatori per inserimento in coda
    player *p = (player *)malloc(sizeof(player));   // Nuovo player
    if (p == NULL) {
        fprintf(stderr, "Errore nell'allocazione della memoria dinamica\n");
        pthread_exit(NULL);
    }

    strcpy(p->name, name);                          // copio il nome
    for (int i = 0; i < QUIZ_COUNT; ++i) 
    {
        p->quiz_infos[i].state = QUIZ_NEW;          // tutti i quiz sono 'non fatti'
        p->quiz_infos[i].score = 0;                 // tutti i punteggi sono a 0
    }
    p->next = NULL;                                 // lo inserirò in coda


    ret = pthread_mutex_lock(&player_list_mutex);         // aspetto di avere accesso alla lista
    if (ret != 0) {
        fprintf(stderr, "Errore nella lock del mutex\n");
        pthread_exit(NULL);
    }

    if (online_players == NULL) 
    {
        online_players = p;                         // caso lista vuota
    } 
    else 
    {
        for (curr = online_players; curr != NULL; curr = curr->next) 
        {
            if (strcmp(curr->name, name) == 0)                  // se esiste già un player con quel nome 
            {
                ret = pthread_mutex_unlock(&player_list_mutex);       // lascio il mutex
                if (ret != 0) {
                    fprintf(stderr, "Errore nella unlock del mutex\n");
                    pthread_exit(NULL);
                }

                free(p);                                        // libero la memoria dinamica
                return NULL;                                    // ritorno NULL
            }
            prev = curr;
        }

        prev->next = p;                             // inserisco in coda
    }
    ++(*online_players_count);                      // incremento il contatore             
    ret = pthread_mutex_unlock(&player_list_mutex);       // lascio il mutex
    if (ret != 0) {
        fprintf(stderr, "Errore nella unlock del mutex\n");
        pthread_exit(NULL);
    }
    return p;
}

// Trasferisce (se presente) il player con nome 'name' da offline_players a online_players. Ritorna un puntatore al player
player *player_login(char *name)
{
    int ret;
    player *curr, *prev = NULL;                     // Puntatori per inserimento e estrazione
    player *p = NULL;                               // Player
    
    ret = pthread_mutex_lock(&player_list_mutex);         // aspetto di avere accesso alla lista
    if (ret != 0) {
        fprintf(stderr, "Errore nella lock del mutex\n");
        pthread_exit(NULL);
    }

    for (curr = offline_players; curr != NULL; curr = curr->next)
    {
        if (strcmp(curr->name, name) == 0)                      // estraggo il giocatore con nome 'name' da offline_players
        {
            p = (player *)malloc(sizeof(player));
            if (p == NULL) {
                fprintf(stderr, "Errore nell'allocazione della memoria dinamica\n");
                pthread_exit(NULL);
            }
            p = curr;

            if (prev == NULL)
            {
                offline_players = curr->next;
            }
            else
            {
                prev->next = curr->next;
            }
            break;
        }
        prev = curr;
    }

    if (p == NULL)
    {
        ret = pthread_mutex_unlock(&player_list_mutex);              // giocatore non presente: ritorno NULL
        if (ret != 0) {
            fprintf(stderr, "Errore nella unlock del mutex\n");
            pthread_exit(NULL);
        }
        return NULL;
    }

    p->next = NULL;                                 // inserisco in coda in online_players

    if (online_players == NULL) 
    {
        online_players = p;                         // caso lista vuota
    } 
    else 
    {
        for (curr = online_players; curr != NULL; curr = curr->next) 
        {
            prev = curr;
        }

        prev->next = p;
    }
    ++(*online_players_count);                      // incremento il contatore
    
    ret = pthread_mutex_unlock(&player_list_mutex);       // lascio il mutex
    if (ret != 0) {
        fprintf(stderr, "Errore nella unlock del mutex\n");
        pthread_exit(NULL);
    }
    return p;
}

// Cambia lo stato del quiz 'theme_id' per il player 'p' in QUIZ_ACTIVE
void player_start_quiz(player *p, int theme_id)
{
    int ret;
    ret = pthread_mutex_lock(&player_list_mutex);     // accesso in scrittura alla lista: serve il mutex
    if (ret != 0) {
        fprintf(stderr, "Errore nella lock del mutex\n");
        pthread_exit(NULL);
    }

    p->quiz_infos[theme_id].state = QUIZ_ACTIVE;

    ret = pthread_mutex_unlock(&player_list_mutex);
    if (ret != 0) {
        fprintf(stderr, "Errore nella unlock del mutex\n");
        pthread_exit(NULL);
    }
}

// Cambia lo stato del quiz 'theme_id' per il player 'p' in QUIZ_DONE
void player_stop_quiz(player *p, int theme_id)
{
    int ret;
    ret = pthread_mutex_lock(&player_list_mutex);     // accesso in scrittura alla lista: serve il mutex
    if (ret != 0) {
        fprintf(stderr, "Errore nella lock del mutex\n");
        pthread_exit(NULL);
    }

    p->quiz_infos[theme_id].state = QUIZ_DONE;

    ret = pthread_mutex_unlock(&player_list_mutex);
    if (ret != 0) {
        fprintf(stderr, "Errore nella unlock del mutex\n");
        pthread_exit(NULL);
    }
}

// Aumenta il punteggio del player 'p' nel quiz 'theme_id' di 'points' punti
void player_update_score(player *p, int theme_id, int points)
{
    int ret;
    ret = pthread_mutex_lock(&player_list_mutex);     // accesso in scrittura alla lista: serve il mutex
    if (ret != 0) {
        fprintf(stderr, "Errore nella lock del mutex\n");
        pthread_exit(NULL);
    }

    p->quiz_infos[theme_id].score += points;

    ret = pthread_mutex_unlock(&player_list_mutex);
    if (ret != 0) {
        fprintf(stderr, "Errore nella unlock del mutex\n");
        pthread_exit(NULL);
    }
}

// Trasferisce (se presente) il player con nome 'name' da online_players a offline_players
// Se il player era a metá di un quiz, questo viene segnato come completato.
void player_logout(char *name) 
{
    player* p;                                      // descrittore del player con nome username (da trovare)
    player *curr, *prev = NULL;                     // puntatori per inserimento e estrazione
    int i, ret;

    ret = pthread_mutex_lock(&player_list_mutex);   // aspetto di avere accesso alla lista
    if (ret != 0) {
        fprintf(stderr, "Errore nella lock del mutex\n");
        pthread_exit(NULL);
    }

    for (curr = online_players; curr != NULL; curr = curr->next)
    {
        if (strcmp(curr->name, name) == 0)          // estraggo da online players: verrà trovato di sicuro
        {
            p = curr;                               // player trovato: mi salvo il puntatore

            if (prev == NULL)
            {
                online_players = curr->next;        // estrazione in testa 
            }
            else
            {
                prev->next = curr->next;
            }
            --(*online_players_count);              // decremento il contatore
            break;
        }
        prev = curr;
    }                                               

    for (i = 0; i < QUESTION_COUNT; ++i)
    {
        p->quiz_infos[i].score = 0;                 // azzero i punteggi del player
        
        if (p->quiz_infos[i].state == QUIZ_ACTIVE) 
        {
            p->quiz_infos[i].state = QUIZ_DONE;     // marchio i quiz lasciati a metá come completati 
        }
    }                                 
    p->next = NULL;                                 // inserimento in coda in offline_players                          

    if (offline_players == NULL) 
    {
        offline_players = p;                        // caso lista vuota
    } 
    else 
    {
        for (curr = offline_players; curr != NULL; curr = curr->next) 
        {
            prev = curr;
        }

        prev->next = p;
    }

    ret = pthread_mutex_unlock(&player_list_mutex);       // lascio il mutex
    if (ret != 0) {
        fprintf(stderr, "Errore nella unlock del mutex\n");
        pthread_exit(NULL);
    }
}

// Carica nei buffer del quiz 'q' il contenuto del file 'path' 
void quiz_load(quiz *q, const char *path)
{
    FILE *file;                                     
    int i;
    char* c;
    
    file = fopen(path, "r");                        // apro il file in sola lettura
    if (file == NULL) {
        perror("Errore nell'apertura di un file:");
        exit(EXIT_FAILURE);
    }

    fgets(q->theme, MAX_LINE_LEN, file);            // estraggo il tema dal file 
    c = strchr(q->theme, '\n');                     // rimuovo il \n
    if (c != NULL) 
    {
		*c = '\0';
	}

    for (i = 0; i < QUESTION_COUNT; i++)
    {
        fgets(q->questions[i], MAX_LINE_LEN, file); // estraggo la domanda 'i' dal file 
        c = strchr(q->questions[i], '\n');          // rimuovo il \n
        if (c != NULL) 
        {
		    *c = '\0';
	    }

        fgets(q->answers[i], MAX_LINE_LEN, file);   // estraggo la risposta 'i' dal file 
        c = strchr(q->answers[i], '\n');            // rimuovo il \n
        if (c != NULL) 
        {
		    *c = '\0';
	    }
    }
    
    fclose(file);                                   // chiudo il file descriptor: da adesso i file non servono
}

// Preleva la domanda numero 'question_index' dal quiz 'theme_id'
char* quiz_fetch_question(int theme_id, int question_index)
{
    return quizzes[theme_id].questions[question_index];
}

// Preleva la risposta numero 'question_index' dal quiz 'theme_id'
char* quiz_fetch_answer(int theme_id, int question_index)
{
    return quizzes[theme_id].answers[question_index];
}


// Ritorna un buffer contenente tutti i quiz che si trovano nello stato 'target_state' per il player 'p'.
// Passando NULL nel campo player* la funzione ritorna tutti i temi
char* quiz_filter_by_state(player *p, qstate target_state)
{
    char *target_themes;
    int i, bytes_written = 0;
    int ret;

    // La dimensione massima del buffer é QUIZ_COUNT * ( 6 + MAX_LINE_LEN + 1)
    //  - QUIZ_COUNT: numero di temi nel quiz
    //  - MAX_LINE_LEN: massima lunghezza del tema
    //  - 6 + 1: caratteri aggiuntivi (numero tema, '-', '\n' e ' ')
    target_themes = malloc(QUIZ_COUNT * ( 6 + MAX_LINE_LEN + 1));
    if (target_themes == NULL) {
        fprintf(stderr, "Errore nell'allocazione della memoria dinamica\n");
        pthread_exit(NULL);
    }

    // accedo ad una struttura dati condivisa: prendo il mutex
    ret = pthread_mutex_lock(&player_list_mutex);
    if (ret != 0) {
        fprintf(stderr, "Errore nella lock del mutex\n");
        pthread_exit(NULL);
    }

    for (i = 0; i < QUIZ_COUNT; ++i)                            
    {
        // il nome del tema 'i' viene scritto in target_themes se:
        //  - non é stato specificato nessun player 
        //  - il tema 'i' é nello stato target_state per il player 'p'
        if ((p == NULL)  || (p->quiz_infos[i].state == target_state))
        {           
            ret = sprintf(target_themes + bytes_written, "%d - %s\n", i + 1, quizzes[i].theme);     
            if (ret <= 0) {
                fprintf(stderr, "Errore nella funzione sprintf\n");
                ret = pthread_mutex_unlock(&player_list_mutex);
                
                if (ret != 0) {
                    fprintf(stderr, "Errore nella unlock del mutex\n");
                    pthread_exit(NULL);
                }
                pthread_exit(NULL);
            }
            bytes_written += ret;
        }
    }

    ret = pthread_mutex_unlock(&player_list_mutex);
    if (ret != 0) {
        fprintf(stderr, "Errore nella unlock del mutex\n");
        pthread_exit(NULL);
    }

    if (bytes_written == 0)                         // se non ho trovato nessun tema ritorno uno spazio
    {
        strcpy(target_themes, " ");
    }

    return target_themes;
}

// Ritorna un buffer contenente tutti i player con il quiz 'theme_id' nello stato 'target_state'
// Passando QUIZ_ANY nel campo qstate la funzione ritorna tutti i player
char* player_filter_by_state(int theme_id, qstate target_state)
{
    player *p;
    int ret, bytes_written = 0;
    
    // La dimensione massima del buffer é (*online_players_count) * (3 + MAX_NAME_LEN + 1)
    //  - *online_players_count: numero di player online
    //  - MAX_NAME_LEN: massima lunghezza del nome
    //  - 3 + 1: caratteri aggiuntivi ('-', '\n' e ' ')
    char *target_players = (char *)malloc((*online_players_count) * (3 + MAX_NAME_LEN + 1));
    if (target_players == NULL) {
        fprintf(stderr, "Errore nell'allocazione della memoria dinamica\n");
        pthread_exit(NULL);
    }

    // accedo ad una struttura dati condivisa: prendo il mutex
    ret = pthread_mutex_lock(&player_list_mutex);
    if (ret != 0) {
        fprintf(stderr, "Errore nella lock del mutex\n");
        pthread_exit(NULL);
    }

    for (p = online_players; p != NULL; p = p->next)
    {
        // il nome del player 'p' viene scritto in target_players se:
        //  - é stato specificato lo stato QUIZ_ANY attraverso target_state
        //  - il tema 'theme_id' é nello stato target_state per il player 'p'
        if ((target_state == QUIZ_ANY) || (p->quiz_infos[theme_id].state == target_state))
        {
            ret = sprintf(target_players + bytes_written, " - %s\n", p->name);
            if (ret <= 0) {
                fprintf(stderr, "Errore nella funzione sprintf\n");

                ret = pthread_mutex_unlock(&player_list_mutex);
                if (ret != 0) {
                    fprintf(stderr, "Errore nella unlock del mutex\n");
                    pthread_exit(NULL);
                }
                pthread_exit(NULL);
            }
            bytes_written += ret;
        }
    }
    ret = pthread_mutex_unlock(&player_list_mutex);
    if (ret != 0) {
        fprintf(stderr, "Errore nella unlock del mutex\n");
        pthread_exit(NULL);
    }

    if (bytes_written == 0)
    {
        strcpy(target_players, " ");                // se non ho trovato nessun giocatore ritorno uno spazio
    }

    return target_players;
}

// Ritorna un buffer contenente la classifica per il tema 'theme_id'
char* player_generate_scoreboard(int theme_id)
{
    typedef struct {
        char name[MAX_NAME_LEN];    // nome del player
        int score;                  // punteggio del player nel tema 'theme_id'
    } rank_entry;   // descrive un entrata della classifica

    // La classifica conterrá al massimo tutti i giocatori online
    rank_entry players_ranking[*online_players_count];
    
    // Giocatori che hanno giocato o stanno giocando al quiz 'theme_id'
    int ranked_players_count = 0;
    
    // Tabella dei punteggi
    char *scoreboard;

    player *p;
    int i, j; 
    int ret, bytes_written = 0;

    ret = pthread_mutex_lock(&player_list_mutex);
    if (ret != 0) {
        fprintf(stderr, "Errore nella lock del mutex\n");
        pthread_exit(NULL);
    }
    
    for (p = online_players; p != NULL; p = p->next)
    {
        // registro in players_ranking i player che:
        //  - hanno giocato al tema 'theme_id'
        //  - stanno giocando al tema 'theme_id'
        if ((p->quiz_infos[theme_id].state == QUIZ_ACTIVE) || (p->quiz_infos[theme_id].state == QUIZ_DONE))
        {
            strcpy(players_ranking[ranked_players_count].name, p->name);                   // registro il nome
            players_ranking[ranked_players_count].score = p->quiz_infos[theme_id].score;   // registro il punteggio
            ranked_players_count++;                                                        // aggiorno il contatore
        }
    }
    ret = pthread_mutex_unlock(&player_list_mutex);       // ho copiato quello che mi serve: lascio il mutex
    if (ret != 0) {
        fprintf(stderr, "Errore nella unlock del mutex\n");
        pthread_exit(NULL);
    }

    // ordino le prime 'ranked_players_count' posizioni di 'players_ranking'
    for (i = 0; i < ranked_players_count - 1; i++)
    {
        // Utilizzo un selection sort: ad ogni terminazione del ciclo interno il giocatore 
        // con il punteggio più alto si trova in posizione 'i'.
        // Ripetendo questo ciclo 'ranked_players_count' volte si ordina l'array.
        for (j = i + 1; j < ranked_players_count; j++)
        {
            if (players_ranking[j].score > players_ranking[i].score)
            {
                rank_entry tmp = players_ranking[i];
                players_ranking[i] = players_ranking[j];
                players_ranking[j] = tmp;
            }
        }
    }

    // La dimensione massima del buffer é (ranked_players_count * ( 5 + MAX_NAME_LEN + 4)) + MAX_LINE_LEN)
    //  - ranked_players_count: numero di player classificati
    //  - MAX_NAME_LEN: massima lunghezza del nome
    //  - 5 + 4: caratteri aggiuntivi (punteggio, '-', '\n' e ' ')
    //  - MAX_LINE_LEN: riga aggiuntiva per la scritta 'Classifica Tema %d\n'
    scoreboard = (char *)malloc((ranked_players_count * ( 5 + MAX_NAME_LEN + 4)) + MAX_LINE_LEN);
    if (scoreboard == NULL) {
        fprintf(stderr, "Errore nell'allocazione della memoria dinamica\n");
        pthread_exit(NULL);
    }

    ret = sprintf(scoreboard + bytes_written, "Classifica Tema %d\n", theme_id + 1);
    if (ret <= 0) {
        fprintf(stderr, "Errore nella funzione sprintf\n");
        pthread_exit(NULL);
    }
    bytes_written += ret;

    for (i = 0; i < ranked_players_count; i++)
    {
        // Scrivo nomi e punteggi in 'scoreboard' prelevandoli da 'players_ranking'
        ret = sprintf(scoreboard + bytes_written, " - %s %d\n", players_ranking[i].name, players_ranking[i].score);
        if (ret <= 0) {
            fprintf(stderr, "Errore nella funzione sprintf\n");
            pthread_exit(NULL);
        }
        bytes_written += ret;
    }

    return scoreboard;
}


// Mostra a video lo stato aggiornato del gioco
void refresh_screen()
{
	char *all_themes = quiz_filter_by_state(NULL, QUIZ_ANY);	// ottengo il buffer con tutti i temi
	char *all_players = player_filter_by_state(-1, QUIZ_ANY);	// ottengo il buffer con tutti i giocatori
	int i;
	
	system("clear");											// pulisco il terminale
	
	printf(	BIG_SEPARATOR
            "|           Trivia Quiz            |\n"
			BIG_SEPARATOR
			"Temi:							     \n"
			"%s									 \r"
			BIG_SEPARATOR
			"\nPartecipanti (%d)				 \n"
			"%s									 \n", all_themes, (*online_players_count), all_players);

	// Per ogni tema, genero la sua classifica e la stampo
	for (i = 0; i < QUIZ_COUNT; ++i) 
	{
		char* scoreboard = player_generate_scoreboard(i);		// ottengo il buffer con la classifica per il tema 'i'
		printf(	"%s\n", scoreboard);	
		free(scoreboard);										// libero la memoria dinamica della classifica
	}

	// Per ogni tema, stampo i giocatori che l'hanno completato
	for (i = 0; i < QUIZ_COUNT; ++i) 
	{
		char* target_players = player_filter_by_state(i, QUIZ_DONE);	// ottengo il buffer con i giocatori che hanno terminato il quiz 'i'
		printf(	"Quiz Tema %d completato\n"
				"%s					\n", i + 1, target_players);

		free(target_players);											// libero la memoria dinamica del buffer dei giocatori
	}

	printf(BIG_SEPARATOR);	

	free(all_players);													// libero la memoria dinamica del buffer dei giocatori
	free(all_themes);													// libero la memoria dinamica del buffer dei temi
}

// Invia sul socket 'socket' un buffer 'buffer' lungo 'len' byte utilizzando il protocollo 'protocol'
// In caso di errore effettua il logout del player (se specificato) in modo che questo possa poi ricollegarsi.
void sv_send(int socket, void* buffer, int len, net_protocol protocol, player* p)
{
    // Ad ogni send aggiungo MSG_NOSIGNAL per evitare che questa termini il processo in caso di disconnessione del destinatario
    int ret, byte_sent = 0;
    int net_len = htonl(len);                                               // converto la dimensione in formato di rete
    
    ret = send(socket, &net_len, sizeof(net_len), MSG_NOSIGNAL);            // comunico la dimensione del messaggio successivo
    if (ret == -1) {
        if (p != NULL) {
            player_logout(p->name);
            refresh_screen();
        }
        perror("Errore nella send (probabile client disconnesso)");
        close(socket);
        pthread_exit(NULL);
    }

    if (protocol == TEXT)
    {                                                                   
        do {                                                                // invio una stringa: potrebbero servirmi più send
            ret = send(socket, (char*)(buffer) + byte_sent, len - byte_sent, MSG_NOSIGNAL);
            if (ret == -1) {
                if (p != NULL) {
                    player_logout(p->name);
                    refresh_screen();
                }
                perror("Errore nella send (probabile client disconnesso)");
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
            if (p != NULL) {
                player_logout(p->name);
                refresh_screen();
            }
            perror("Errore nella send (probabile client disconnesso)");
            close(socket);
            pthread_exit(NULL);
        } 
    } 
}

// Riceve sul socket 'socket' un buffer 'buffer' lungo al massimo 'max_len' byte utilizzando il protocollo 'protocol'
// In caso di errore effettua il logout del player in modo che questo possa poi ricollegarsi.
void sv_recv(int socket, void* buffer, int max_len, net_protocol protocol, player* p)
{
    int msg_len;
    int ret, byte_read = 0;

	ret = recv(socket, &msg_len, sizeof(msg_len), 0);                     // ricevo la dimesione del messaggio successivo
    if (ret == -1) {
        if (p != NULL) {
            player_logout(p->name);
            refresh_screen();
        }
        perror("Errore nella recv");
        close(socket);
        pthread_exit(NULL);
    }
    if (ret == 0) {                                                     
        if (p != NULL) {  
            player_logout(p->name);
            fprintf(stderr, "Client '%s' disconnesso\n", p->name);

            // Se un client si disconnette mostro questo messaggio per 1 secondo
            // dopo aver fatto questo stampo lo stato aggiornato del gioco.      
            sleep(1);
            refresh_screen();
        }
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
                if (p != NULL) {
                    player_logout(p->name);
                    refresh_screen();
                }
                perror("Errore nella recv");
                close(socket);
                pthread_exit(NULL);
            }
            if (ret == 0) {
                if (p != NULL) {
                    player_logout(p->name);
                    fprintf(stderr, "Client '%s' disconnesso\n", p->name);
                    
                    sleep(1);
                    refresh_screen();
                }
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
            if (p != NULL) {
                player_logout(p->name);
                refresh_screen();
            }
            perror("Errore nella recv");
            close(socket);
            pthread_exit(NULL);
        }
        if (ret == 0) {
            if (p != NULL) {
                player_logout(p->name);
                fprintf(stderr, "Client '%s' disconnesso\n", p->name);
                    
                sleep(1);
                refresh_screen();
            }
            close(socket);
            pthread_exit(NULL);
        } 
    }
}
