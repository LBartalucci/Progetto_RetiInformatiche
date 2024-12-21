#include "libserver.h"


extern trivia trivia_set[QUIZ_NUMBER];

extern player *players;
extern int *player_counter;
extern pthread_mutex_t player_list_mutex;


void trivia_init(trivia* quiz, char path[])
{
	int i;
	
	quiz->fd = fopen(path, "r");
	fgets(quiz->theme, MAX_FILELINE_LENGHT, quiz->fd);	
	remove_carriage_return(quiz->theme);

	for (i = 0; i < QUESTION_NUMBER ; ++i) {
		fgets(quiz->questions[i], MAX_FILELINE_LENGHT, quiz->fd);
	}

	for (i = 0; i < QUESTION_NUMBER ; ++i) {
		fgets(quiz->answers[i], MAX_FILELINE_LENGHT, quiz->fd);
		remove_carriage_return(quiz->answers[i]);
	}

	fclose(quiz->fd);
}

player* player_init(char name[])
{
	player *p, *q; 
	player *new_player;
	int i;

	new_player = (player*)malloc(sizeof(player));
	check_errors(new_player, MALLOC);

	strcpy(new_player->name, name);
	for (i = 0; i < QUIZ_NUMBER; ++i) {
		new_player->quizzes[i].score = 0;
		new_player->quizzes[i].state = NEW;
	}
	new_player->next = NULL;
	
	pthread_mutex_lock(&player_list_mutex);
	if (players == NULL) {
		players = new_player;

		pthread_mutex_unlock(&player_list_mutex);
		return new_player;
	}

	for (p = players; p != NULL; p = p->next) {
		if (strcmp(p->name, name) == 0) {
			free(new_player);
			
			pthread_mutex_unlock(&player_list_mutex);
			return NULL;
		}
		q = p;
	}
	q->next = new_player;
	pthread_mutex_unlock(&player_list_mutex);

    return new_player;
}

char* get_themes(player* p, quiz_state target_state)
{	
	int i, ret, bytes_written = 0;
	char *themes = (char*)malloc(sizeof(char) * QUIZ_NUMBER * (MAX_FILELINE_LENGHT + 6));
	check_errors(themes, MALLOC);

    for (i = 0; i < QUIZ_NUMBER; ++i) {
		if (p != NULL) {
			if (p->quizzes[i].state == target_state) {
				ret = sprintf(themes + bytes_written, "%d - %s\n", i + 1, trivia_set[i].theme);
				check_errors(&ret, SPRINTF);
			}
		} 
		else {
			ret = sprintf(themes + bytes_written, "%d - %s\n", i + 1, trivia_set[i].theme);
			check_errors(&ret, SPRINTF);
		}
		
		bytes_written += ret;
	}

	if (bytes_written == 0) {
		free(themes);
		return NULL;
	}

	return themes;
}

char* get_target_players(int theme_id, quiz_state target_state)
{
	player *p;
	int ret, bytes_written = 0;
	char *target_players;
	
	if (*player_counter == 0) {
		target_players = (char*)malloc(sizeof(char) * (MAX_USERNAME_LENGHT + 4));
		check_errors(target_players, MALLOC);
		strcpy(target_players, " ");
		
		return target_players;
	}

	target_players = (char*)malloc(sizeof(char) * (*player_counter) * (MAX_USERNAME_LENGHT + 4));
	check_errors(target_players, MALLOC);

	for (p = players; p != NULL; p = p->next) {
		if ((target_state == ANY) || (p->quizzes[theme_id].state == target_state)) {
			ret = sprintf(target_players + bytes_written, " - %s\n", p->name);
			check_errors(&ret, SPRINTF);

			bytes_written += ret;
		}
	}

	return target_players;
}

char* get_question(int theme_id, int question_number)
{
    return trivia_set[theme_id].questions[question_number];
}

char* get_answer(int theme_id, int answer_number)
{
    return trivia_set[theme_id].answers[answer_number];
}

char* get_scoreboard(int theme_id)
{
	typedef struct rank_entry {
		char name[MAX_USERNAME_LENGHT];
		int score;
	} rank_entry;
	
	rank_entry tmp_rankings [*player_counter];
	player *p;
	int ret, bytes_written = 0;
	int i, j, actual_players = 0;
	char *standings;
	
	for (p = players; p != NULL; p = p->next) {
		if ((p->quizzes[theme_id].state == DONE) | (p->quizzes[theme_id].state == ONGOING)) {
			strcpy(tmp_rankings[actual_players].name, p->name);
			tmp_rankings[actual_players].score = p->quizzes[theme_id].score;
			
			++actual_players;
		}
	}

	if (actual_players == 0) {
		standings = (char*)malloc(sizeof(char) * (MAX_USERNAME_LENGHT + 6));
		check_errors(standings, MALLOC);
		strcpy(standings, " ");

		return standings;
	}

	for (i = 0; i < actual_players - 1; ++i) {
        rank_entry swap_entry;
		int pos_max = i;

        for (j = i + 1; j < actual_players; ++j) {
            if (tmp_rankings[j].score > tmp_rankings[pos_max].score) {
                pos_max = j;
            }
        }
        swap_entry = tmp_rankings[i];
        tmp_rankings[i] = tmp_rankings[pos_max];
        tmp_rankings[pos_max] = swap_entry;
    }
	
	standings = (char*)malloc(sizeof(char) * actual_players * (MAX_USERNAME_LENGHT + 6));
	check_errors(standings, MALLOC);

	for (i = 0; i < actual_players; ++i) {
		ret = sprintf(standings + bytes_written, "- %s %d\n", tmp_rankings[i].name, tmp_rankings[i].score);
		check_errors(&ret, SPRINTF);

		bytes_written += ret;
	}
		
	return standings;
}