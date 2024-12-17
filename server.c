#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

void remove_carriage_return(char* buf)
{
	char* c = strchr(buf, '\n');
	if (c != NULL) *c = '\0';
}

#define MAX_LINE_LENGHT 64
#define MAX_PATH_LENGHT 16
#define MAX_QUIZ_NUMBER 3
#define MAX_ANSWER_NUMBER 5
#define MAX_QUESTION_NUMBER 5


struct trivia{
	char theme [MAX_LINE_LENGHT];
	char questions [MAX_QUESTION_NUMBER] [MAX_LINE_LENGHT];
	char answers [MAX_ANSWER_NUMBER] [MAX_LINE_LENGHT];
	FILE* fd;
};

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

#define MAX_USERNAME_LENGHT 32

enum status {NEW, ONGOING, DONE};

struct player_rank{
	char username [MAX_USERNAME_LENGHT];
	int score;
	enum status s;
	struct player_rank* next;
};

struct player{
	char username [MAX_USERNAME_LENGHT];
	struct player* next;
};

struct player* players;
int* players_counter;

void refresh_screen()
{
	struct player* p;
	int i;
	
	system("clear");
	//print con i temi bellina

	printf("Partecipanti (%d)\n", players_counter);
	for (p = players; p != NULL; p = p->next) {
		printf("- %s\n", p->username);
	}

	for (i = 0; i < MAX_QUIZ_NUMBER; ++i) {

	}
}

void print_quiz_standings(int quiz_id)
{

}

int main()
{
	int i;
	for (i = 0; i < MAX_QUIZ_NUMBER; ++i) {
		char file_path[MAX_PATH_LENGHT];

		sprintf(file_path, "./quiz%d.txt", i);
		trivia_init(&quizzes[i], file_path);
	}
	
	players = NULL;
	players_counter = (int*)malloc(sizeof(int));
	*players_counter = 0;

	return 0;
}