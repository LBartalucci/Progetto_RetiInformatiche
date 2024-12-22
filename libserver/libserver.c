#include "libserver.h"


extern quiz quizzes[QUIZ_COUNT];

extern player *player_list;
extern int *player_count;

extern pthread_mutex_t player_list_mutex;


void quiz_load(quiz* q, const char* path) 
{
    FILE* file = fopen(path, "r");

    fgets(q->theme, MAX_LINE_LEN, file);
    remove_carriage_return(q->theme);

    for (int i = 0; i < QUESTION_COUNT; ++i) 
	{
        fgets(q->questions[i], MAX_LINE_LEN, file);
        remove_carriage_return(q->questions[i]);

        fgets(q->answers[i], MAX_LINE_LEN, file);
        remove_carriage_return(q->answers[i]);
    }

    fclose(file);
}


player* player_create(const char* name) {
    player* new_player = (player*)malloc(sizeof(player));

    strcpy(new_player->name, name);
    for (int i = 0; i < QUIZ_COUNT; ++i) {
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


char* quiz_list_themes(const player* p, qstate target_state) 
{
	int bytes_written = 0;
    char* buffer = (char*)malloc(QUIZ_COUNT * (MAX_LINE_LEN + 6));
    
    for (int i = 0; i < QUIZ_COUNT; ++i) 
	{
        if ((p == NULL) || (p->quiz_states[i].state == target_state)) 
		{
            int ret = sprintf(buffer + bytes_written, "%d - %s\n", i + 1, quizzes[i].theme);
            bytes_written += ret;
        }
    }

    if (bytes_written == 0) 
	{
        free(buffer);
        return NULL;
    }

    return buffer;
}

char* quiz_list_players(int theme_id, qstate target_state) 
{
	int bytes_written = 0;
	char* buffer = malloc(MAX_PLAYERS_ONLINE * (MAX_NAME_LEN + 6));
    
    pthread_mutex_lock(&player_list_mutex);

    for (player* p = player_list; p != NULL; p = p->next) 
	{
        if (target_state == QUIZ_ANY || p->quiz_states[theme_id].state == target_state) 
		{
            int ret = sprintf(buffer + bytes_written, "- %s\n", p->name);
            bytes_written += ret;
        }
    }
    pthread_mutex_unlock(&player_list_mutex);

    if (bytes_written == 0) 
	{
        free(buffer);
        return NULL;
    }

    return buffer;
}


const char* quiz_fetch_question(int theme_id, int question_index) 
{
    return quizzes[theme_id].questions[question_index];
}

const char* quiz_fetch_answer(int theme_id, int question_index) 
{
    return quizzes[theme_id].answers[question_index];
}

char* quiz_generate_scoreboard(int theme_id) {
    typedef struct {
        char name[MAX_NAME_LEN];
        int score;
    } rank_entry;

    rank_entry player_rankings[MAX_PLAYERS_ONLINE];
	int players_ranked = 0;
	
	pthread_mutex_lock(&player_list_mutex);

    for (player* p = player_list; p != NULL; p = p->next) 
	{
        if ((p->quiz_states[theme_id].state == QUIZ_ACTIVE) || (p->quiz_states[theme_id].state == QUIZ_DONE)) 
		{
            strcpy(player_rankings[players_ranked].name, p->name);
            player_rankings[players_ranked].score = p->quiz_states[theme_id].score;
            
			players_ranked++;
        }
        
    }
    pthread_mutex_unlock(&player_list_mutex);

    if (player_count == 0) 
	{
        char* empty_scoreboard = (char*)malloc(sizeof(char));
        strcpy(empty_scoreboard, " ");
        return empty_scoreboard;
    }

    for (int i = 0; i < player_count - 1; ++i) 
	{
        for (int j = i + 1; j < player_count; ++j) 
		{
            if (player_rankings[j].score > player_rankings[i].score) 
			{
                rank_entry tmp = player_rankings[i];
                player_rankings[i] = player_rankings[j];
                player_rankings[j] = tmp;
            }
        }
    }

    char* scoreboard = (char*)malloc(players_ranked * (MAX_NAME_LEN + 8));
    int bytes_written = 0;

    for (int i = 0; i < player_count; ++i) 
	{
        int ret = sprintf(scoreboard + bytes_written, "%s - %d\n", player_rankings[i].name, player_rankings[i].score);
        
        bytes_written += ret;
    }

    return scoreboard;
}
