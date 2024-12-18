#include "player.h"

struct player* players;
int* player_counter;

char* generate_scoreboard(int q_id)
{
	struct rank_entry {
		char username[MAX_USERNAME_LENGHT];
		int score;
	} tmp_rankings[*player_counter];
	
	struct player* p;
	char* standings;
	int i, j, actual_players = 0;
	int ret, byte_written = 0;

	for (p = players; p != NULL; p = p->next) {
		if ((p->quizzes[q_id].state == DONE) | (p->quizzes[q_id].state == ONGOING)) {
			
			strcpy(tmp_rankings[actual_players].username, p->username);
			tmp_rankings[actual_players].score = p->quizzes[q_id].score;
			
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
	
	standings = (char*)malloc(sizeof(char) * actual_players * MAX_STANDINGS_LENGHT);

	for (i = 0; i < actual_players; ++i) {
		ret = sprintf(&standings[byte_written], "- %s %d\n", tmp_rankings[i].username, tmp_rankings[i].score);

		if (ret < 0) {
			//gestione errore
		}

		byte_written += ret;
	}
		
	return standings;
}
