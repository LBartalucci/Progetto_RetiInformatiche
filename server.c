#include "libshared/my_protocol.h"

#include "libserver/player.h"
#include "libserver/trivia.h"


extern struct trivia trivia_set[QUIZ_NUMBER];
extern struct player* players;
extern int* player_counter;

void print_state();


int main()
{
	int i;

	players = NULL;

	player_counter = (int*)malloc(sizeof(int));
	*player_counter = 0;

	for (i = 0; i < QUIZ_NUMBER; ++i) {
		char file_path[MAX_FILEPATH_LENGHT];

		sprintf(file_path, "./quiz/quiz%d.txt", i);
		trivia_init(&trivia_set[i], file_path);
	}

	/*
	struct sockaddr_in my_addr, cl_addr;	
	int sd, client_sd;

	sd = socket(AF_INET, SOCK_STREAM, 0);
	
	my_addr.sin_family = AF_INET;
	my_addr.sin_port = htons(PORT);
	inet_pton(AF_INET, "127.0.0.1", &my_addr.sin_addr);

	bind(sd, (struct sockaddr*) &my_addr, sizeof(my_addr));
	listen(sd, MAX_WAITING_PLAYERS);	
	*/

	print_state();

	return 0;
}


void print_state()
{
	struct player* p;
	int i;
	
	system("clear");
	
	printf(	"        Trivia Quiz		\n"
			"#-------------------------#\n"
			"Temi:						\n");
	
	for (i = 0; i < QUIZ_NUMBER; ++i) {
		printf(	"%d - %s					\n", i + 1, trivia_set[i].theme);
	}
		
			
	printf(	"#-------------------------#\n"
			"\nPartecipanti (%d)		\n", *player_counter);

	for (p = players; p != NULL; p = p->next) {
		printf(	" - %s						\n", p->username);
	}
	
	printf(	"				            \n");

	for (i = 0; i < QUIZ_NUMBER; ++i) {
		printf(	"Classifica %s				\n"
				"%s							\n", trivia_set[i].theme, generate_scoreboard(i));	
	}

	for (i = 0; i < QUIZ_NUMBER; ++i) {
		printf(	"Quiz %s completato			\n", trivia_set[i].theme);

		for (p = players; p != NULL; p = p->next) {
			if (p->quizzes[i].state == DONE) {
				printf(" - %s						\n", p->username);
			}
		}
		printf("\n");
	}

	printf(	"#-------------------------#\n");	
}