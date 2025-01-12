#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>

#include "libserver.h"

extern player *online_players;                              // Lista giocatori online
extern int *online_players_count;                           // Contatore giocatori online
extern player *offline_players;                             // Lista giocatori offline
extern pthread_mutex_t player_list_mutex;                   // Mutex per accesso alle due liste e al contatore

extern quiz quizzes[QUIZ_COUNT];                            // Array di quiz

// Inzializza le due liste, il mutex, e l'array di quiz
void trivia_init()
{
	int i;
    
    online_players = NULL;
    online_players_count = (int *)malloc(sizeof(int));      // contatore allocato nell'heap in modo che sia condiviso
    *online_players_count = 0;                          

    pthread_mutex_init(&player_list_mutex, NULL);           // mutex inizializzato con attributi di default: parte da 1

    for (i = 0; i < QUIZ_COUNT; ++i) 
	{
        char file_path[MAX_PATH_LEN];
        	
        sprintf(file_path, "./quiz/quiz%d.txt", i);         // costruisco il path del file 
        quiz_load(&quizzes[i], file_path);                  // carico tema, domande e risposte da quel file
    }
}


// Crea un player con nome 'name' (se disponibile) e lo inserisce in online_players. Ritorna un puntatore al player
player *player_create(char *name)
{
    player *curr, *prev;                            // Puntatori per inserimento in coda
    player *p = (player *)malloc(sizeof(player));   // Nuovo player

    strcpy(p->name, name);                          // copio il nome
    for (int i = 0; i < QUIZ_COUNT; ++i) 
    {
        p->quiz_infos[i].state = QUIZ_NEW;          // tutti i quiz sono 'non fatti'
        p->quiz_infos[i].score = 0;                 // tutti i punteggi sono a 0
    }
    p->next = NULL;                                 // lo inserirò in coda


    pthread_mutex_lock(&player_list_mutex);         // aspetto di avere accesso alla lista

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
                pthread_mutex_unlock(&player_list_mutex);       // lascio il mutex
                free(p);                                        // libero la memoria dinamica
                return NULL;                                    // ritorno NULL
            }
            prev = curr;
        }

        prev->next = p;                             // inserisco in coda
    }
    ++(*online_players_count);                      // incremento il contatore             
    pthread_mutex_unlock(&player_list_mutex);       // lascio il mutex
    return p;
}

// Trasferisce (se presente) il player con nome 'name' da offline_players a online_players. Ritorna un puntatore al player
player *player_login(char *name)
{
    player *curr, *prev = NULL;                     // Puntatori per inserimento e estrazione
    player *p = NULL;                               // Player
    
    pthread_mutex_lock(&player_list_mutex);         // aspetto di avere accesso alla lista

    for (curr = offline_players; curr != NULL; curr = curr->next)
    {
        if (strcmp(curr->name, name) == 0)                      // estraggo il giocatore con nome 'name' da offline_players
        {
            p = (player *)malloc(sizeof(player));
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
        pthread_mutex_unlock(&player_list_mutex);              // giocatore non presente: ritorno NULL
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
    pthread_mutex_unlock(&player_list_mutex);       // lascio il mutex

    return p;
}

// Cambia lo stato del quiz 'theme_id' per il player 'p' in QUIZ_ACTIVE
void player_start_quiz(player *p, int theme_id)
{
    pthread_mutex_lock(&player_list_mutex);     // accesso in scrittura alla lista: serve il mutex

    p->quiz_infos[theme_id].state = QUIZ_ACTIVE;

    pthread_mutex_unlock(&player_list_mutex);
}

// Cambia lo stato del quiz 'theme_id' per il player 'p' in QUIZ_DONE
void player_stop_quiz(player *p, int theme_id)
{
    pthread_mutex_lock(&player_list_mutex);     // accesso in scrittura alla lista: serve il mutex

    p->quiz_infos[theme_id].state = QUIZ_DONE;

    pthread_mutex_unlock(&player_list_mutex);
}

// Aumenta il punteggio del player 'p' nel quiz 'theme_id' di 'points' punti
void player_update_score(player *p, int theme_id, int points)
{
    pthread_mutex_lock(&player_list_mutex);     // accesso in scrittura alla lista: serve il mutex

    p->quiz_infos[theme_id].score += points;

    pthread_mutex_unlock(&player_list_mutex);
}

// Trasferisce (se presente) il player 'p' da online_players a offline_players
void player_logout(player* p) 
{
    player *curr, *prev = NULL;                     // puntatori per inserimento e estrazione
    int i;

    pthread_mutex_lock(&player_list_mutex);         // aspetto di avere accesso alla lista
    for (i = 0; i < QUESTION_COUNT; ++i)
    {
        p->quiz_infos[i].score = 0;                 // azzero i punteggi del player
    }

    for (curr = online_players; curr != NULL; curr = curr->next)
    {
        if (curr == p)                              // estraggo da online players: verrà trovato di sicuro
        {
            if (prev == NULL)
            {
                online_players = curr->next;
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

    pthread_mutex_unlock(&player_list_mutex);       // lascio il mutex
}

// Carica nei buffer del quiz 'q' il contenuto del file 'path' 
void quiz_load(quiz *q, const char *path)
{
    FILE *file;
    int i;
    char* c;
    
    file = fopen(path, "r");

    fgets(q->theme, MAX_LINE_LEN, file);
    c = strchr(q->theme, '\n');
    if (c != NULL) 
    {
		*c = '\0';
	}

    for (i = 0; i < QUESTION_COUNT; i++)
    {
        fgets(q->questions[i], MAX_LINE_LEN, file);
        c = strchr(q->questions[i], '\n');
        if (c != NULL) 
        {
		    *c = '\0';
	    }

        fgets(q->answers[i], MAX_LINE_LEN, file);
        c = strchr(q->answers[i], '\n');
        if (c != NULL) 
        {
		    *c = '\0';
	    }
    }
    
    fclose(file);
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


// Ritorna un buffer contenente tutti i quiz che si trovano nello stato target_state per il player 'p'
char* quiz_filter_by_state(player *p, qstate target_state)
{
    char *target_themes;
    int i, bytes_written = 0;

    target_themes = malloc(QUIZ_COUNT * ( 6 + MAX_LINE_LEN + 1)); 
    
    for (i = 0; i < QUIZ_COUNT; ++i)
    {
        if ((p == NULL)  || (p->quiz_infos[i].state == target_state))
        {
            int ret = sprintf(target_themes + bytes_written, "%d - %s\n", i + 1, quizzes[i].theme);
            bytes_written += ret;
        }
    }

    if (bytes_written == 0)
    {
        strcpy(target_themes, " ");
    }

    return target_themes;
}

// Ritorna un buffer contenente tutti i player con il quiz 'theme_id' nello stato 'target_state'
char* player_filter_by_state(int theme_id, qstate target_state)
{
    player *p;
    int bytes_written = 0;
    char *target_players = (char *)malloc((*online_players_count) * (3 + MAX_NAME_LEN + 1));

    pthread_mutex_lock(&player_list_mutex);

    for (p = online_players; p != NULL; p = p->next)
    {
        if ((target_state == QUIZ_ANY) || (p->quiz_infos[theme_id].state == target_state))
        {
            int ret = sprintf(target_players + bytes_written, " - %s\n", p->name);
            if (ret < 0)
            {
                pthread_mutex_unlock(&player_list_mutex);
                free(target_players);
                return NULL;
            }

            bytes_written += ret;
        }
    }

    pthread_mutex_unlock(&player_list_mutex);

    if (bytes_written == 0)
    {
        strcpy(target_players, " ");
    }

    return target_players;
}

// Ritorna un buffer contenente la classifica per il tema 'theme_id'
char* player_generate_scoreboard(int theme_id)
{
    typedef struct {
        char name[MAX_NAME_LEN];
        int score;
    } rank_entry;

    rank_entry player_rankings[*online_players_count];
    player *p;
    int i, j, player_ranked = 0;
    int ret, bytes_written = 0;
    char *scoreboard;

    pthread_mutex_lock(&player_list_mutex);
    for (p = online_players; p != NULL; p = p->next)
    {
        if ((p->quiz_infos[theme_id].state == QUIZ_ACTIVE) || (p->quiz_infos[theme_id].state == QUIZ_DONE))
        {
            strcpy(player_rankings[player_ranked].name, p->name);
            player_rankings[player_ranked].score = p->quiz_infos[theme_id].score;
            player_ranked++;
        }
    }
    pthread_mutex_unlock(&player_list_mutex);

    for (i = 0; i < player_ranked - 1; i++)
    {
        for (j = i + 1; j < player_ranked; j++)
        {
            if (player_rankings[j].score > player_rankings[i].score)
            {
                rank_entry tmp = player_rankings[i];
                player_rankings[i] = player_rankings[j];
                player_rankings[j] = tmp;
            }
        }
    }

    scoreboard = (char *)malloc((player_ranked * ( 5 + MAX_NAME_LEN + 4)) + MAX_LINE_LEN);

    ret = sprintf(scoreboard + bytes_written, "Classifica Tema %d\n", theme_id + 1);
    bytes_written += ret;

    for (i = 0; i < player_ranked; i++)
    {
        ret = sprintf(scoreboard + bytes_written, "%s - %d\n", player_rankings[i].name, player_rankings[i].score);
        if (ret < 0)
        {
            free(scoreboard);
            return NULL;
        }

        bytes_written += ret;
    }

    return scoreboard;
}

