#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>

#include "libserver/player.h"
#include "libserver/trivia.h"
#include "libserver/server_constants.h"
#include "libshared/libshared.h"
#include "libshared/shared_constants.h"


quiz quizzes [QUIZ_COUNT];

player *online_players;
int *online_player_count;

player *offline_players;


pthread_mutex_t player_list_mutex;
	
void refresh_screen()
{
	char *all_players = player_filter_by_state(-1, QUIZ_ANY);
	char *all_themes = quiz_filter_by_state(NULL, QUIZ_ANY);
	int i;
	
	system("clear");
	
	printf(	BIG_SEPARATOR
			"              Trivia Quiz               \n"
			BIG_SEPARATOR
			" Temi:									 \n"
			"%s										 \r"
			BIG_SEPARATOR
			"\n Partecipanti (%d)					 \n"
			"%s										 \n", all_themes, *online_player_count, all_players);

	for (i = 0; i < QUIZ_COUNT; ++i) 
	{
		char* scoreboard = player_generate_scoreboard(i);

		printf(	"%s\n", scoreboard);	

		free(scoreboard);
	}

	for (i = 0; i < QUIZ_COUNT; ++i) 
	{
		char* current_theme = quiz_fetch_theme(i);
		char* target_players = player_filter_by_state(i, QUIZ_DONE);

		printf(	" Quiz %s completato\n"
				"%s					\n", current_theme, target_players);

		free(target_players);
	}

	printf(	BIG_SEPARATOR);	

	free(all_players);
	free(all_themes);
}

void game_data_init()
{
    //int ret, 
	int i;
    
    online_players = NULL;
    online_player_count = (int *)malloc(sizeof(int));
    *online_player_count = 0;

    pthread_mutex_init(&player_list_mutex, NULL);

    for (i = 0; i < QUIZ_COUNT; ++i) 
	{
        char file_path[MAX_PATH_LEN];

        sprintf(file_path, "./quiz/quiz%d.txt", i);
        quiz_load(&quizzes[i], file_path);
    }
}

int server_socket_init(struct sockaddr_in *my_addr, size_t *addr_len)
{
    int sd = socket(AF_INET, SOCK_STREAM, 0);
    
    my_addr->sin_family = AF_INET;
    my_addr->sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, "127.0.0.1", &my_addr->sin_addr);

    bind(sd, (struct sockaddr *)my_addr, *addr_len);

    listen(sd, MAX_PLAYERS_WAITING);

    return sd;
}

void* handle_client(void* socket_pointer);

int main()
{	
	struct sockaddr_in my_addr;
	size_t addr_len = sizeof(my_addr);

	pthread_t client_thread;
	//int ret
	int listen_sd, client_sd;
	
	game_data_init();
	
	listen_sd = server_socket_init(&my_addr, &addr_len);

	refresh_screen();

	for (;;)
	{
		int *client_sd_copy = (int*)malloc(sizeof(int));
		client_sd = accept(listen_sd, (struct sockaddr*) &my_addr, (socklen_t*) &addr_len);

		*client_sd_copy = client_sd;
		pthread_create(&client_thread, NULL, handle_client, client_sd_copy);
	}

	return 0;
}


void* handle_client(void* socket_pointer)
{
	int socket = *((int*)socket_pointer);
	
	player *cl_p;
	char name [MAX_NAME_LEN];
	char feedback [MAX_ERROR_LEN];

	free(socket_pointer);
	
	while (1)
	{
    	my_recv(socket, name, MAX_NAME_LEN, TEXT);
		
    	if ((cl_p = player_login(name)) != NULL)
    	{
        	strcpy(feedback, "OK");
			my_send(socket, feedback, strlen(feedback) + 1, TEXT);
			break;
    	}
    	else if ((cl_p = player_create(name)) != NULL)
    	{
        	strcpy(feedback, "OK");
			my_send(socket, feedback, strlen(feedback) + 1, TEXT);
			break;
    	}
    	else
    	{
        	strcpy(feedback, " Username non disponibile, riprova");
        	my_send(socket, feedback, strlen(feedback) + 1, TEXT);
    	}
	}
	
	refresh_screen();
	
	while (1)
	{
		int i, theme_choice, question_count;
		char *themes;
		
		themes = quiz_filter_by_state(cl_p, QUIZ_NEW);
		my_send(socket, themes, strlen(themes) + 1, TEXT);
		
		if (strcmp(themes, " ") == 0)
		{
			break;
		}

		while (1) 
		{
			my_recv(socket, &theme_choice, sizeof(int), BINARY); 
			--theme_choice;

			if ((theme_choice >= 0) && (theme_choice < QUIZ_COUNT) && (cl_p->quiz_states[theme_choice].state != QUIZ_DONE))
			{
				strcpy(feedback, "OK");
				my_send(socket, feedback, strlen(feedback) + 1, TEXT);
				break;
			}
			else
			{
				strcpy(feedback, " Tema non disponibile, riprova");
				my_send(socket, feedback, strlen(feedback) + 1, TEXT);
			}
		}

		player_start_quiz(cl_p, theme_choice);
		refresh_screen();

		question_count = QUESTION_COUNT;
		my_send(socket, &question_count, sizeof(int), BINARY);

		for (i = 0; i < QUESTION_COUNT; ++i) 
		{
			char cl_answer[MAX_LINE_LEN];

			my_send(socket, quiz_fetch_question(theme_choice, i), MAX_LINE_LEN, TEXT);
			my_recv(socket, cl_answer, MAX_LINE_LEN, TEXT);
		
			if (strcmp(cl_answer, "show score") == 0) 
			{
				char *scoreboard = player_generate_scoreboard(theme_choice);
				my_send(socket, scoreboard, strlen(scoreboard) + 1, TEXT);

				--i;
				free(scoreboard);
				continue;
			}

			if (strcmp(cl_answer, "endquiz") == 0) 
			{
				player_stop_quiz(cl_p, theme_choice);
				player_logout(cl_p);
				
				refresh_screen();

				pthread_exit(NULL);
			}

			strcpy(feedback, " Risposta sbagliata");

			if (strcasecmp(cl_answer, quiz_fetch_answer(theme_choice, i)) == 0) 
			{
				player_update_score(cl_p, theme_choice, 1);
				refresh_screen();

				strcpy(feedback, " Risposta corretta");
			}

			my_send(socket, feedback, strlen(feedback) + 1, TEXT);
		}	
		player_stop_quiz(cl_p, theme_choice);
		refresh_screen();

		free(themes);
	}
	player_logout(cl_p);
	refresh_screen();
	
	pthread_exit(NULL);
	return NULL;
}



