#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

// il server include la sua libreria e quella condivisa
#include "modserver/libserver.h"
#include "modshared/libshared.h"

quiz quizzes [QUIZ_COUNT];				// array contene

player *online_players;					// lista dei giocatori online
int *online_players_count;				// contatore dei giocatori online
player *offline_players;				// lista dei giocatori offline
pthread_mutex_t player_list_mutex;		// mutex per accesso alle due liste
	
// stampa la schermata aggiornandola	
void refresh_screen()
{
	char *all_players = player_filter_by_state(-1, QUIZ_ANY);	// ottengo un buffer con tutti i giocatori
	char *all_themes = quiz_filter_by_state(NULL, QUIZ_ANY);	// ottengo un buffer con tutti i temi
	int i;
	
	system("clear");											// pulisco il terminale
	
	printf(	"            Trivia Quiz            \n"
			BIG_SEPARATOR
			"Temi:									 \n"
			"%s										 \r"
			BIG_SEPARATOR
			"\nPartecipanti (%d)					 \n"
			"%s										 \n", all_themes, *online_players_count, all_players);

	for (i = 0; i < QUIZ_COUNT; ++i) 
	{
		char* scoreboard = player_generate_scoreboard(i);		// ottengo un buffer con la classifica per il tema i
		printf(	"%s\n", scoreboard);	

		free(scoreboard);										// libero il buffer (era allocato dinamicamente)
	}

	for (i = 0; i < QUIZ_COUNT; ++i) 
	{
		char* target_players = player_filter_by_state(i, QUIZ_DONE);	// ottengo un buffer con i giocatori che hanno terminato il quiz i
		printf(	"Quiz Tema %d completato\n"
				"%s					\n", i + 1, target_players);

		free(target_players);											// libero il buffer (era allocato dinamicamente)
	}

	printf(BIG_SEPARATOR);	

	free(all_players);													
	free(all_themes);													// libero i buffer (erano allocati dinamicamente)
}

void* handle_client(void* socket_pointer);

int main()
{	
	int listen_sd, ret;					// socket su cui si accodano le richieste
	struct sockaddr_in my_addr;
	size_t addr_len = sizeof(my_addr);
	pthread_t client_thread;			// descrittore del thread del client

	trivia_init();						// inizializzo le strutture dati del quiz
	
	listen_sd = server_socket_init(&my_addr, &addr_len);	// inizializzo il socket su cui farò listen
	refresh_screen();										// mostro a schermo lo stato del quiz

	for (;;)
	{
		int *client_sd = (int*)malloc(sizeof(int));

		// ottengo il socket su cui comunicare con il client
		// il suo socket descriptor è allocato in memoria dinamica per essere condiviso con il thread del client										
		*client_sd = accept(listen_sd, (struct sockaddr*) &my_addr, (socklen_t*) &addr_len);

		pthread_create(&client_thread, NULL, handle_client, client_sd);
	}

	return 0;
}


void* handle_client(void* socket_pointer)
{
	int socket = *((int*)socket_pointer);
	player *cl_p;
	int theme_count;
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
        	strcpy(feedback, "Username non disponibile, riprova");
        	my_send(socket, feedback, strlen(feedback) + 1, TEXT);
    	}
	}
	
	refresh_screen();
	theme_count = QUIZ_COUNT;
	my_send(socket, &theme_count, sizeof(int), BINARY);

	while (1)
	{
		int i, theme_choice, question_count;
		char *themes = quiz_filter_by_state(cl_p, QUIZ_NEW);
		
		if (strcmp(themes, " ") == 0)
		{
			strcpy(themes, "TEMI ESAURITI");
			my_send(socket, themes, strlen(themes) + 1, TEXT);
			//disconnetti client
			break;
		}

		my_send(socket, themes, strlen(themes) + 1, TEXT);
		
		while (1) 
		{
			my_recv(socket, &theme_choice, sizeof(int), BINARY); 
			--theme_choice;

			if ((theme_choice >= 0) && (theme_choice < QUIZ_COUNT) && (cl_p->quiz_infos[theme_choice].state != QUIZ_DONE))
			{
				strcpy(feedback, "OK");
				my_send(socket, feedback, strlen(feedback) + 1, TEXT);
				break;
			}
			else
			{
				strcpy(feedback, "Tema non disponibile, riprova");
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
				int j;
				for (j = 0; j < QUIZ_COUNT; ++j)
				{
					char *scoreboard = player_generate_scoreboard(j);
					my_send(socket, scoreboard, strlen(scoreboard) + 1, TEXT);
					free(scoreboard);
				}
				--i;
				continue;
			}

			if (strcmp(cl_answer, "endquiz") == 0) 
			{
				player_stop_quiz(cl_p, theme_choice);
				player_logout(cl_p);
				
				refresh_screen();

				pthread_exit(NULL);
			}

			strcpy(feedback, "Risposta sbagliata");

			if (strcasecmp(cl_answer, quiz_fetch_answer(theme_choice, i)) == 0) 
			{
				player_update_score(cl_p, theme_choice, 1);
				refresh_screen();

				strcpy(feedback, "Risposta corretta");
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
}



