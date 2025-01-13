#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

// Il server include la sua libreria e quella condivisa
#include "modserver/libserver.h"
#include "modshared/libshared.h"

player          *online_players;                     // Lista giocatori online
int             *online_players_count;               // Contatore giocatori online
player          *offline_players;                    // Lista giocatori offline
pthread_mutex_t player_list_mutex;                   // Mutex per accesso alle due liste e al contatore

quiz            quizzes[QUIZ_COUNT];                 // Array di quiz
	

// Gestisce tutte le azioni di un client
void* handle_client(void* socket_pointer);

int main()
{	
	pthread_t client_thread;								
	struct sockaddr_in my_addr;
	size_t addr_len = sizeof(my_addr);	
	int listen_sd, ret;					
	
	trivia_init();											// inizializzo liste, mutex e quiz					
	
	listen_sd = server_socket_init(&my_addr, &addr_len);	// inizializzo il socket di ascolto
	
	refresh_screen();										

	for (;;)
	{
		// Alloco in memoria condivisa (heap) lo spazio per il socket descriptor 
		int *client_sd = (int*)malloc(sizeof(int));		
		if (client_sd == NULL) {
			fprintf(stderr, "Errore nell'allocazione della memoria dinamica\n");
			close(listen_sd);
			pthread_exit(NULL);
		}	
										
		// Assegno a client_sd il descrittore del socket dove comunicare con il client
		*client_sd = accept(listen_sd, (struct sockaddr*) &my_addr, (socklen_t*) &addr_len);
		if (*client_sd == -1) {
			perror("Errore nella accept:");
			close(listen_sd);
			free(client_sd);
			pthread_exit(NULL);
		}

		// Avvio il thread relativo al client passandogli il socket su cui comunicare.
		// Il descrittore client_thread verrà sovrascritto ogni volta, ma questo non genera problemi.
		ret = pthread_create(&client_thread, NULL, handle_client, client_sd);
		if (ret != 0) {
			fprintf(stderr, "Errore nella creazione di un thread\n");
			close(*client_sd);
			close(listen_sd);
			free(client_sd);
			pthread_exit(NULL);
		}
	}

	return 0;
}



void* handle_client(void* socket_pointer)
{
	player *client_player;									// Puntatore al player del client 
	int 	theme_count;									// Numero di temi disponibili
	char 	name 	 [MAX_NAME_LEN];						// Nome del player del client						
	char 	feedback [MAX_ERROR_LEN];						// Buffer per messaggi di errore da mandare al client
	int 	sd = *((int*)socket_pointer);					// Socket descriptor passato dal thread padre
	
	// Continuo a chiedere un username al client fino a quando non ne inserisce uno valido
	while (1)
	{
    	sv_recv(sd, name, MAX_NAME_LEN, TEXT, NULL);						// ricevo il nome scelto dall'utente

    	if ((client_player = player_login(name)) != NULL)					// Controllo che sia un vecchio giocatore disconnesso 
    	{																	// provando a fare login con il nome proposto
        	strcpy(feedback, "OK");									
			sv_send(sd, feedback, strlen(feedback) + 1, TEXT, client_player);		// login riuscito: gli dó l'ok
			break;
		}
    	else if ((client_player = player_create(name)) != NULL)				// Login fallito: provo a creare un nuovo player con il nome scelto
    	{
        	strcpy(feedback, "OK");
			sv_send(sd, feedback, strlen(feedback) + 1, TEXT, client_player);		// creazione riuscita: gli dó l'ok
			break;
    	}
    	else
    	{
        	strcpy(feedback, "Username non disponibile, riprova");	
        	sv_send(sd, feedback, strlen(feedback) + 1, TEXT, NULL);		// comunico al client che il nome scelto non è disponibile
    	}
	}

	refresh_screen();																
	theme_count = QUIZ_COUNT;
	sv_send(sd, &theme_count, sizeof(int), BINARY, client_player);					// invio al client il numero di temi disponibili

	// Continuo a inviare al client i temi disponibili fino a quando:
	//  - non ci sono più temi disponibili 
	//	- il client invia 'endquiz'
	while (1)
	{
		int 	theme_choice;				// Tema scelto dal client								
		int 	question_count;				// Numero di domande previste dal tema scelto dal client
		int i = 0;

		// Riempio il buffer con i temi a cui il client non ha ancora giocato
		char *themes = quiz_filter_by_state(client_player, QUIZ_NEW);
		
		if (strcmp(themes, " ") == 0)								// non ci sono temi disponibili
		{	
			strcpy(themes, "TEMI ESAURITI");				
			sv_send(sd, themes, strlen(themes) + 1, TEXT, client_player);	// comunico al client che ha finito i temi disponibili
			break;
		}

		sv_send(sd, themes, strlen(themes) + 1, TEXT, client_player);		// invio al client i temi disponibili
		
		// Continuo a chiedere un numero di tema al client fino a quando non ne inserisce uno valido
		while (1) 
		{
			sv_recv(sd, &theme_choice, sizeof(int), BINARY, client_player); 
			--theme_choice;											// decremento in modo che corrisponda alla posizione nell'array di quiz

			// Invio al client un messaggio di errore se:
			//	- il numero che ha inviato non corrisponde a nessun tema
			//	- il numero che ha inviato corrisponde a un tema che ha già fatto
			// In tutti gli altri casi dó l'ok al client
			if ((theme_choice >= 0) && (theme_choice < QUIZ_COUNT) && (client_player->quiz_infos[theme_choice].state != QUIZ_DONE))
			{
				strcpy(feedback, "OK");
				sv_send(sd, feedback, strlen(feedback) + 1, TEXT, client_player);
				break;
			}
			else
			{
				strcpy(feedback, "Tema non disponibile, riprova");
				sv_send(sd, feedback, strlen(feedback) + 1, TEXT, client_player);
			}
		}

		player_start_quiz(client_player, theme_choice);						// il player inizia il quiz
		refresh_screen();

		question_count = QUESTION_COUNT;
		sv_send(sd, &question_count, sizeof(int), BINARY, client_player);	// invio al client le domande previste da questo tema

		while (i < QUESTION_COUNT) 
		{
			char client_answer[MAX_LINE_LEN];

			sv_send(sd, quiz_fetch_question(theme_choice, i), MAX_LINE_LEN, TEXT, NULL);	// invio la domanda 'i'
			sv_recv(sd, client_answer, MAX_LINE_LEN, TEXT, client_player);					// ricevo la risposta del client
		
			// il client ha inviato 'show score': gli invio le classifiche
			if (strcmp(client_answer, "show score") == 0) 
			{
				int j;
				for (j = 0; j < QUIZ_COUNT; ++j)
				{
					char *scoreboard = player_generate_scoreboard(j);
					sv_send(sd, scoreboard, strlen(scoreboard) + 1, TEXT, client_player);	// invio, per ogni tema, la sua classifica
					free(scoreboard);
				}
				// Visto che il client non ha risposto alla domanda ma ha inviato un comando
            	// client e server non incrementano il contatore (i): in questo modo dopo 
            	// le classifiche il invio di nuovo la stessa domanda e il l'utente puó rispondere.
				continue;
			}

			// Il client ha inviato endquiz: 
			//  - termino il quiz
			//  - faccio logout e termino i quiz
			//  - chiudo il socket e termino il thread
			if (strcmp(client_answer, "endquiz") == 0) 		
			{
				player_logout(client_player->name);				// il player viene messo tra i player offline e i punteggi vanno persi
				
				refresh_screen();
				
				close(sd);										// chiudo il socket
				free(socket_pointer);
				free(themes);									// libero la memoria dinamica del socket descriptor	
				pthread_exit(NULL);								// termino il thread
			}

			strcpy(feedback, "Risposta sbagliata");

			// Controllo se la risposta é corretta senza distinguere tra maiscole e minuscole
			if (strcasecmp(client_answer, quiz_fetch_answer(theme_choice, i)) == 0) 
			{
				player_update_score(client_player, theme_choice, 1);
				refresh_screen();

				strcpy(feedback, "Risposta corretta");
			}

			sv_send(sd, feedback, strlen(feedback) + 1, TEXT, client_player);	// invio l'esito della domanda	
			++i;																// incremento il contatore
		}	
		player_stop_quiz(client_player, theme_choice);							// ho finito le domande: termino il quiz
		refresh_screen();

		free(themes);															// libero la memoria dinamica del buffer dei temi
	}
	player_logout(client_player->name);							// temi esauriti: faccio logout e disconnetto
	refresh_screen();
	close(sd);													// chiudo il socket
	free(socket_pointer);										// libero la memoria dinamica del socket descriptor	
	pthread_exit(NULL);											// termino il thread
}



