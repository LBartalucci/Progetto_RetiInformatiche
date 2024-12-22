#include "player.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>


extern player *player_list;
extern int *player_count;

extern pthread_mutex_t player_list_mutex;


player* player_create(char *name)
{
    player *new_player = (player *)malloc(sizeof(player));

    strcpy(new_player->name, name);
    for (int i = 0; i < QUIZ_COUNT; ++i) 
    {
        new_player->quiz_states[i].state = QUIZ_NEW;
        new_player->quiz_states[i].score = 0;
    }
    new_player->next = NULL;

    pthread_mutex_lock(&player_list_mutex);

    if (player_list == NULL) 
    {
        player_list = new_player;
    } 
    else 
    {
        player *p, *q;
        for (p = player_list; p != NULL; p = p->next) 
        {
            if (strcmp(p->name, name) == 0) 
            {
                pthread_mutex_unlock(&player_list_mutex);
                free(new_player);
                return NULL; 
            }
            q = p;
        }

        q->next = new_player;
    }
    (*player_count)++;
    pthread_mutex_unlock(&player_list_mutex);

    return new_player;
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

char* player_filter_by_state(int theme_id, qstate target_state)
{
    player *p;
    int i, bytes_written = 0;
    char *target_players = (char *)malloc(MAX_PLAYERS_ONLINE * (MAX_NAME_LEN + 6));

    pthread_mutex_lock(&player_list_mutex);

    for (p = player_list; p != NULL; p = p->next)
    {
        if ((target_state == QUIZ_ANY) || (p->quiz_states[theme_id].state == target_state))
        {
            int ret = sprintf(target_players + bytes_written, "- %s\n", p->name);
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
    int i, j, player_ranked = 0, bytes_written = 0;
    char *scoreboard;

    pthread_mutex_lock(&player_list_mutex);
    for (p = player_list; p != NULL; p = p->next)
    {
        if ((p->quiz_states[theme_id].state == QUIZ_ACTIVE) || (p->quiz_states[theme_id].state == QUIZ_DONE))
        {
            strcpy(player_rankings[player_ranked].name, p->name);
            player_rankings[player_ranked].score = p->quiz_states[theme_id].score;
            player_ranked++;
        }
    }
    pthread_mutex_unlock(&player_list_mutex);

    if (player_ranked == 0)
    {
        scoreboard = (char *)malloc(sizeof(char) * 2);
        strcpy(scoreboard, " ");
        return scoreboard;
    }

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

    scoreboard = (char *)malloc(player_ranked * ( 4 + MAX_NAME_LEN + 4));

    for (i = 0; i < player_ranked; i++)
    {
        int ret = sprintf(scoreboard + bytes_written, "%s - %d\n", player_rankings[i].name, player_rankings[i].score);
        if (ret < 0)
        {
            free(scoreboard);
            return NULL;
        }

        bytes_written += ret;
    }

    return scoreboard;
}

