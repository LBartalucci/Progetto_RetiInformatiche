#include "player.h"

struct player* players;

int compare_score(const void* a, const void* b)
{
	const struct tmp_rank* ra = (const struct tmp_rank*)a;
    const struct tmp_rank* rb = (const struct tmp_rank*)b;
	return rb->score - ra->score;
}

char* generate_standings(int q_id)
{
	struct tmp_rank tmp_array[MAX_ONLINE_PLAYERS];
	struct player* p;
	char rank_buffer[MAX_STANDINGS_LENGHT];
	int i, actual_players = 0;

	for (p = players; p != NULL; p = p->next) {
		if (p->info[q_id].state == DONE) {
			strcpy(tmp_array[actual_players].username, p->username);
			tmp_array[actual_players].score = p->info[q_id].score;
			++actual_players;
		}
	}

	qsort(tmp_array, actual_players, sizeof(struct tmp_rank), compare_score);
	
	char* standings = (char*)malloc(sizeof(char) * actual_players * MAX_STANDINGS_LENGHT);

	standings[0] = '\0';
	for (i = 0; i < actual_players; ++i) {
		sprintf(rank_buffer, "- %s %d\n", tmp_array[i].username, tmp_array[i].score);
		strcat(standings, rank_buffer);
	}
		
	return standings;
}
