#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define MAX_QUIZ_NUMBER 3
#define MAX_QUESTION_NUMBER 5
#define MAX_LINE_LENGHT 64

void remove_carriage_return(char* buf)
{
	char* c = strchr(buf, '\n');
	if (c != NULL) *c = '\0';
}

struct trivia{
	char theme[MAX_LINE_LENGHT];
	char quiz [MAX_QUESTION_NUMBER * 2] [MAX_LINE_LENGHT];
	FILE* fd;
};

void trivia_init(struct trivia* q, char path[])
{
	int i;
	q->fd = fopen(path, "r");

	fgets(q->theme, MAX_LINE_LENGHT, q->fd);	
	remove_carriage_return(q->theme);	

	for (i = 0; i < MAX_QUESTION_NUMBER * 2; ++i) 
	{
		fgets(q->quiz[i], MAX_LINE_LENGHT, q->fd);
		remove_carriage_return(q->quiz[i]);
	}
}

int main()
{
	struct trivia quizzes[MAX_QUIZ_NUMBER];
	
	trivia_init(&quizzes[0], "./quiz0.txt");
	trivia_init(&quizzes[1], "./quiz1.txt");
	trivia_init(&quizzes[2], "./quiz2.txt");

	
	return 0;
}