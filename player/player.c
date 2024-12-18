#include "player.h"

struct player* players;

int uname_aviable(char *try)
{
    struct player* p;
	
	for (p = players; p != NULL; p = p->next) {
		if (strcmp(p->username, try) == 0)
			return 0;
	}
	return 1;
}

struct player *player_init(char *username)
{
	struct player* p = (struct player*)malloc(sizeof(struct player));
	int i;

	strcpy(p->username, username);
	p->next = NULL;
	
	for (i = 0; i < MAX_QUIZ_NUMBER; ++i) {
		p->info[i].score = 0;
		p->info[i].state = NEW;
	}
	return p;
}

void player_register(char* username)
{
	struct player *p, *new_p;
	new_p = player_init(username);

	if (players == NULL) {
		players = new_p;
		return;
	}

	for(p = players; p->next != NULL; p = p->next);
	p->next = new_p;
	return;
}


int compare_score(const void *a, const void *b)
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
		if ((p->info[q_id].state == DONE) | (p->info[q_id].state == ONGOING)) {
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
