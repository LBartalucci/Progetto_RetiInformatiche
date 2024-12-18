#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "constants.h"


enum status {NEW, ONGOING, DONE};

struct quiz_info {
	enum status state;
	int score;
};

struct player {
	char username [MAX_USERNAME_LENGHT];
	struct quiz_info quizzes [QUIZ_NUMBER];
	struct player* next;
};


char* generate_scoreboard(int);