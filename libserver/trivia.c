#include "trivia.h"


struct trivia trivia_set[QUIZ_NUMBER];


void trivia_init(struct trivia* quiz, char path[])
{
	int i;
	char* c;
	
	quiz->fd = fopen(path, "r");
	fgets(quiz->theme, MAX_FILELINE_LENGHT, quiz->fd);	
	
	// tolgo il \n dal nome del tema 
	c = strchr(quiz->theme, '\n');
	if (c != NULL) {
		*c = '\0';
	}

	for (i = 0; i < QUESTION_NUMBER ; ++i) {
		fgets(quiz->questions[i], MAX_FILELINE_LENGHT, quiz->fd);
	}

	for (i = 0; i < ANSWER_NUMBER ; ++i) {
		fgets(quiz->answers[i], MAX_FILELINE_LENGHT, quiz->fd);
	}

	fclose(quiz->fd);
}

