#include "player.h"


extern struct player* players;
extern int* player_counter;

extern pthread_mutex_t player_list_mutex;

int register_player(char username[])
{
	struct player	*p, *q; 
	struct player* new_player;
	int i;

	new_player = (struct player*)malloc(sizeof(struct player));
	strcpy(new_player->username, username);
	for (i = 0; i < QUIZ_NUMBER; ++i) {
		new_player->quizzes[i].score = 0;
		new_player->quizzes[i].state = NEW;
	}
	new_player->next = NULL;
	
	pthread_mutex_lock(&player_list_mutex);

	if (players == NULL) {
		players = new_player;
		return 1;
	}

	for (p = players; p != NULL; p = p->next) {
		if (strcmp(p->username, username) == 0) {
			free(new_player);
			return -1;
		}
		
		q = p;
	}
	q->next = new_player; 

	pthread_mutex_unlock(&player_list_mutex);
    return 1;
}


void update_score(char username[], int theme_id, int val)
{
	struct player* p;

	for (p = players; p != NULL; p = p->next) {
		if (strcmp(p->username, username) == 0) {
			pthread_mutex_lock(&player_list_mutex);

			p->quizzes[theme_id].score += val;

			pthread_mutex_unlock(&player_list_mutex);
		}
	}
}


char *get_scoreboard(int theme_id)
{
	struct rank_entry {
		char username[MAX_USERNAME_LENGHT];
		int score;
	} tmp_rankings[*player_counter];
	
	struct player* p;
	char* standings;
	int i, j, actual_players = 0;
	int ret, bytes_written = 0;

	for (p = players; p != NULL; p = p->next) {
		if ((p->quizzes[theme_id].state == DONE) | (p->quizzes[theme_id].state == ONGOING)) {
			
			strcpy(tmp_rankings[actual_players].username, p->username);
			tmp_rankings[actual_players].score = p->quizzes[theme_id].score;
			
			++actual_players;
		}
	}

	for (i = 0; i < actual_players - 1; ++i) {
        struct rank_entry tmp_entry;
		int pos_max = i;

        for (j = i + 1; j < actual_players; ++j) {
            if (tmp_rankings[j].score > tmp_rankings[pos_max].score) {
                pos_max = j;
            }
        }
        
        tmp_entry = tmp_rankings[i];
        tmp_rankings[i] = tmp_rankings[pos_max];
        tmp_rankings[pos_max] = tmp_entry;
    }
	
	standings = (char*)malloc(sizeof(char) * actual_players * (MAX_USERNAME_LENGHT + 6));

	for (i = 0; i < actual_players; ++i) {
		ret = sprintf(standings + bytes_written, "- %s %d\n", tmp_rankings[i].username, tmp_rankings[i].score);

		if (ret < 0) {
			//gestione errore
		}

		bytes_written += ret;
	}
		
	return standings;
}


char* get_target_players(int theme_id, enum status target_state)
{
    struct player *p;
	char* target_players = (char*)malloc(sizeof(char) * (*player_counter) * (MAX_USERNAME_LENGHT + 4));
	int ret, bytes_written = 0;

	for (p = players; p != NULL; p = p->next) {
		if ((target_state == ANY) || (p->quizzes[theme_id].state == target_state)) {
			ret = sprintf(target_players + bytes_written, " - %s\n", p->username);

			if (ret < 0){
				// gestione errore
			}

			bytes_written += ret;
		}
	}

	return target_players;
}
