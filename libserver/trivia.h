#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "constants.h"


struct trivia {
	char theme [MAX_FILELINE_LENGHT];
	char questions [QUESTION_NUMBER] [MAX_FILELINE_LENGHT];
	char answers [ANSWER_NUMBER] [MAX_FILELINE_LENGHT];
	FILE* fd;
};


void trivia_init(struct trivia*, char[]);

char* get_themes();
char* get_question(int, int);

int check_answer(int, int, char[]); 
