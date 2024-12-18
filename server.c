#include <unistd.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>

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
			"#-----------------#\n"
			"Temi:				\n");
	
	for (i = 0; i < MAX_QUIZ_NUMBER; ++i)
		printf("%d - %s			\n", i + 1, quizzes[i].theme);
	
	printf("#-----------------#\n");

	names_buffer[0] = '\0';
	for (p = players; p != NULL; p = p->next) {
		char formatted_name[MAX_USERNAME_LENGHT + 3];

		sprintf(formatted_name, "- %s\n", p->username);
		strcat(names_buffer, formatted_name);
		++counter;
	}

	printf(	"Partecipanti (%d)\n"
			"%s\n", counter, names_buffer);
	
	for (i = 0; i < MAX_QUIZ_NUMBER; ++i) {
		printf(	"Punteggio %s\n"
				"%s\n", quizzes[i].theme, generate_standings(i));	
	}

	for (i = 0; i < MAX_QUIZ_NUMBER; ++i) {
		printf("Quiz %s completato\n", quizzes[i].theme);

		for (p = players; p != NULL; p = p->next) 
		{
			if (p->info[i].state == DONE) 
				printf("- %s\n", p->username);
		}
		printf("\n");
	}
	printf("#-----------------#\n");				
}

void handle_client(int* client_sd)
{
	char themes_buffer[MAX_QUIZ_NUMBER * (MAX_LINE_LENGHT + 5)];
	char client_name[MAX_USERNAME_LENGHT];
	int i, sock = *client_sd;

	for (;;) {
		my_recv(client_sd, client_name, MAX_USERNAME_LENGHT);
	
		if (uname_aviable(client_name) == 1)
			break;

		char error_buf[MAX_ERROR_LENGHT];
		strcpy(error_buf, "non univoco");
		my_send(sock, error_buf, strelen(error_buf));
	}
	
	player_register(client_name);

	themes_buffer[0] = '\0';
	for (i = 0; i < MAX_QUIZ_NUMBER; ++i) {
		char formatted_themes[MAX_LINE_LENGHT + 5];
		sprintf(formatted_themes, "%d - %s\n", i + 1, quizzes[i].theme);
		strcat(themes_buffer, formatted_themes);
	}

	my_send(sock, themes_buffer, strlen(themes_buffer));
	int* choice;
	
	my_recv(sock, choice, sizeof(choice));
	
}

void my_send(int sd, char* buffer, int buffer_size)
{
	int msg_lenght = strlen(buffer);

	send(sd, msg_lenght, sizeof(msg_lenght), 0);
	send(sd, buffer, msg_lenght, 0);
}

void my_recv(int sd, char* buffer, int buffer_size)
{
	int msg_lenght;
	recv(sd, &msg_lenght, sizeof(msg_lenght), 0);
	
	msg_lenght = ntohl(msg_lenght);
	
	do {
		recv(sd, buffer, msg_lenght, 0);
	} while(0); //condizione

}

int main()
{

  	int i, sd, client_sd;
	struct sockaddr_in my_addr, cl_addr;	

	players = NULL;

	for (i = 0; i < MAX_QUIZ_NUMBER; ++i) {
		char file_path[MAX_PATH_LENGHT];

		sprintf(file_path, "./quiz/quiz%d.txt", i);
		trivia_init(&quizzes[i], file_path);
	}

	sd = socket(AF_INET, SOCK_STREAM, 0);
	
	my_addr.sin_family = AF_INET;
	my_addr.sin_port = htons(PORT);
	inet_pton(AF_INET, "127.0.0.1", &my_addr.sin_addr);

	bind(sd, (struct sockaddr*) &my_addr, sizeof(my_addr));
	listen(sd, MAX_WAITING_PLAYERS);	

	refresh_screen();
	for(;;)
	{	
		pthread_t tr;
		size_t len = sizeof(cl_addr);
        client_sd = accept(sd, (struct sockaddr*)&cl_addr, &len);
	
		pthread_create(tr, NULL, handle_client, &client_sd);
	}

	return 0;
}