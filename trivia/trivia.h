#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../utility/utility.h"

struct trivia {
	char theme [MAX_LINE_LENGHT];
	char questions [MAX_QUESTION_NUMBER] [MAX_LINE_LENGHT];
	char answers [MAX_ANSWER_NUMBER] [MAX_LINE_LENGHT];
	FILE* fd;
};

void trivia_init(struct trivia*, char[]);

