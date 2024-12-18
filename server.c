#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "player/player.h"
#include "trivia/trivia.h"

extern struct trivia quizzes[MAX_QUIZ_NUMBER];
extern struct player* players;

void refresh_screen()
{
	char names_buffer[MAX_ONLINE_PLAYERS * (MAX_USERNAME_LENGHT + 3)];
	struct player* p;
	int i, counter = 0;
	
	system("clear");
	
	printf(	"Trivia Quiz		\n"
			"-------------------\n"
			"Temi:				\n");
	
	for (i = 0; i < MAX_QUIZ_NUMBER; ++i)
		printf("%d - %s			\n", i + 1, quizzes[i].theme);
	
	printf("-------------------\n");

	names_buffer[0] = '\0';
	for (p = players; p != NULL; p = p->next) {
		char formatted_name[MAX_USERNAME_LENGHT + 3];

		sprintf(formatted_name, "- %s\n", p->username);
		strcat(names_buffer, formatted_name);
		++counter;
	}

	printf(	"Partecipanti (%d)\n"
			"%s", counter, names_buffer);
	
	for (i = 0; i < MAX_QUIZ_NUMBER; ++i) 
		printf(	"Punteggio %s\n"
				"%s", quizzes[i].theme, generate_standings(i));	
				
}

int main()
{
	int i;
	for (i = 0; i < MAX_QUIZ_NUMBER; ++i) {
		char file_path[MAX_PATH_LENGHT];

		sprintf(file_path, "./quiz/quiz%d.txt", i);
		trivia_init(&quizzes[i], file_path);
	}
	
	players = NULL;

	struct player *a,*b;
	a = (struct player *)malloc(sizeof(struct player));
	b = (struct player *)malloc(sizeof(struct player));
	
	players = b;
	b->next = a;
	a->next = NULL;
	strcpy(a->username, "Lore");
	strcpy(b->username, "Mario");
	
	
	a->info[0].state=DONE;
	a->info[0].score = 12;
	b->info[0].state=DONE;
	b->info[0].score = 1;
	

	refresh_screen();
	return 0;
}