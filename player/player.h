#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../utility/utility.h"

enum status {NEW, ONGOING, DONE};

struct quiz_data {
	enum status state;
	int score;
};

struct player {
	char username [MAX_USERNAME_LENGHT];
	struct quiz_data info [MAX_QUIZ_NUMBER];
	struct player* next;
};

struct tmp_rank {
	char username[MAX_USERNAME_LENGHT];
	int score;
};

int uname_aviable(char*);

struct player* player_init(char*);
void player_register(char*);

int compare_score(const void*, const void*);
char* generate_standings(int);