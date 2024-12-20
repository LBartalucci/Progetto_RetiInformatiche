#include "trivia.h"


extern struct trivia trivia_set[QUIZ_NUMBER];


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

		c = strchr(quiz->answers[i], '\n');
		if (c != NULL) {
			*c = '\0';
		}
	}

	fclose(quiz->fd);
}


char* get_themes()
{
	char* themes = (char*)malloc(sizeof(char) * QUIZ_NUMBER * (MAX_FILELINE_LENGHT + 6));
	int i, ret, bytes_written = 0;

    for (i = 0; i < QUIZ_NUMBER; ++i) {
		ret = sprintf(themes + bytes_written, "%d - %s\n", i + 1, trivia_set[i].theme);
	
		if (ret < 0) {
			//gestione errore
		}

		bytes_written += ret;
	}

	return themes;
}

char* get_question(int theme_id, int question_number)
{
    return trivia_set[theme_id].questions[question_number];
}

int check_answer(int theme_id, int answer_number, char answer[])
{
	if (strcmp(trivia_set[theme_id].answers[answer_number], answer) == 0) {
		return 1;
	}
		
	return 0;
}
