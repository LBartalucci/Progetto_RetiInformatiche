#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "constants.h"


enum status {NEW, ONGOING, DONE, ANY};

struct quiz_info {
	enum status state;
	int score;
};

struct player {
	char username [MAX_USERNAME_LENGHT];
	struct quiz_info quizzes [QUIZ_NUMBER];
	struct player* next;
};


int register_player(char[]);

void update_score(char[], int, int);

char* get_scoreboard(int);
char* get_target_players(int, enum status);
