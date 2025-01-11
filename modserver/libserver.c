#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>

#include "libserver.h"

extern player *online_players;
extern player *offline_players;
extern int *online_player_count;
extern pthread_mutex_t player_list_mutex;

extern quiz quizzes[QUIZ_COUNT];


void trivia_init()
{
	int i;
    
    online_players = NULL;
    online_player_count = (int *)malloc(sizeof(int));
    *online_player_count = 0;

    pthread_mutex_init(&player_list_mutex, NULL);

    for (i = 0; i < QUIZ_COUNT; ++i) 
	{
        char file_path[MAX_PATH_LEN];
        	
        sprintf(file_path, "./quiz/quiz%d.txt", i);
        quiz_load(&quizzes[i], file_path);
    }
}


player *player_create(char *name)
{
    player *curr, *prev;
    player *p = (player *)malloc(sizeof(player));

    strcpy(p->name, name);
    for (int i = 0; i < QUIZ_COUNT; ++i) 
    {
        p->quiz_states[i].state = QUIZ_NEW;
        p->quiz_states[i].score = 0;
    }
    p->next = NULL;


    pthread_mutex_lock(&player_list_mutex);

    if (online_players == NULL) 
    {
        online_players = p;
    } 
    else 
    {
        for (curr = online_players; curr != NULL; curr = curr->next) 
        {
            if (strcmp(curr->name, name) == 0) 
            {
                pthread_mutex_unlock(&player_list_mutex);
                free(p);
                return NULL; 
            }
            prev = curr;
        }

        prev->next = p;
    }
    ++(*online_player_count);
    pthread_mutex_unlock(&player_list_mutex);
    return p;
}

player *player_login(char *name)
{
    player *curr, *prev = NULL;
    player *p = NULL;
    
    pthread_mutex_lock(&player_list_mutex);

    for (curr = offline_players; curr != NULL; curr = curr->next)
    {
        if (strcmp(curr->name, name) == 0)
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
        pthread_mutex_unlock(&player_list_mutex);
        return NULL;
    }

    p->next = NULL;

    if (online_players == NULL) 
    {
        online_players = p;
    } 
    else 
    {
        for (curr = online_players; curr != NULL; curr = curr->next) 
        {
            prev = curr;
        }

        prev->next = p;
    }
    ++(*online_player_count);
    pthread_mutex_unlock(&player_list_mutex);

    return p;
}

void player_start_quiz(player *p, int theme_id)
{
    pthread_mutex_lock(&player_list_mutex);

    p->quiz_states[theme_id].state = QUIZ_ACTIVE;

    pthread_mutex_unlock(&player_list_mutex);
}

void player_stop_quiz(player *p, int theme_id)
{
    pthread_mutex_lock(&player_list_mutex);

    p->quiz_states[theme_id].state = QUIZ_DONE;

    pthread_mutex_unlock(&player_list_mutex);
}

void player_update_score(player *p, int theme_id, int points)
{
    pthread_mutex_lock(&player_list_mutex);

    p->quiz_states[theme_id].score += points;

    pthread_mutex_unlock(&player_list_mutex);
}

void player_logout(player* p) 
{
    player *curr, *prev = NULL;
    int i;

    pthread_mutex_lock(&player_list_mutex);
    for (i = 0; i < QUESTION_COUNT; ++i)
    {
        p->quiz_states[i].score = 0;
    }

    for (curr = online_players; curr != NULL; curr = curr->next)
    {
        if (curr == p)
        {
            if (prev == NULL)
            {
                online_players = curr->next;
            }
            else
            {
                prev->next = curr->next;
            }
            --(*online_player_count);
            break;
        }
        prev = curr;
    }

    p->next = NULL;

    if (offline_players == NULL) 
    {
        offline_players = p;
    } 
    else 
    {
        for (curr = offline_players; curr != NULL; curr = curr->next) 
        {
            prev = curr;
        }

        prev->next = p;
    }

    pthread_mutex_unlock(&player_list_mutex);
}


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

char* quiz_fetch_question(int theme_id, int question_index)
{
    return quizzes[theme_id].questions[question_index];
}

char* quiz_fetch_answer(int theme_id, int question_index)
{
    return quizzes[theme_id].answers[question_index];
}


char* quiz_filter_by_state(player *p, qstate target_state)
{
    char *target_themes;
    int i, bytes_written = 0;

    target_themes = malloc(QUIZ_COUNT * ( 6 + MAX_LINE_LEN + 1)); 
    
    for (i = 0; i < QUIZ_COUNT; ++i)
    {
        if ((p == NULL)  || (p->quiz_states[i].state == target_state))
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

char* player_filter_by_state(int theme_id, qstate target_state)
{
    player *p;
    int bytes_written = 0;
    char *target_players = (char *)malloc(MAX_PLAYERS_ONLINE * (3 + MAX_NAME_LEN + 1));

    pthread_mutex_lock(&player_list_mutex);

    for (p = online_players; p != NULL; p = p->next)
    {
        if ((target_state == QUIZ_ANY) || (p->quiz_states[theme_id].state == target_state))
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

char* player_generate_scoreboard(int theme_id)
{
    typedef struct {
        char name[MAX_NAME_LEN];
        int score;
    } rank_entry;

    rank_entry player_rankings[MAX_PLAYERS_ONLINE];
    player *p;
    int i, j, player_ranked = 0;
    int ret, bytes_written = 0;
    char *scoreboard;

    pthread_mutex_lock(&player_list_mutex);
    for (p = online_players; p != NULL; p = p->next)
    {
        if ((p->quiz_states[theme_id].state == QUIZ_ACTIVE) || (p->quiz_states[theme_id].state == QUIZ_DONE))
        {
            strcpy(player_rankings[player_ranked].name, p->name);
            player_rankings[player_ranked].score = p->quiz_states[theme_id].score;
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

