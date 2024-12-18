#include "trivia.h"

struct trivia quizzes[MAX_QUIZ_NUMBER];

void trivia_init(struct trivia* quiz, char path[])
{
	int i;
	quiz->fd = fopen(path, "r");

	fgets(quiz->theme, MAX_LINE_LENGHT, quiz->fd);	
	remove_carriage_return(quiz->theme);	

	for (i = 0; i < MAX_QUESTION_NUMBER ; ++i) 
	{
		fgets(quiz->questions[i], MAX_LINE_LENGHT, quiz->fd);
		remove_carriage_return(quiz->questions[i]);
	}

	for (i = 0; i < MAX_ANSWER_NUMBER ; ++i) 
	{
		fgets(quiz->answers[i], MAX_LINE_LENGHT, quiz->fd);
		remove_carriage_return(quiz->answers[i]);
	}

	fclose(quiz->fd);
}
