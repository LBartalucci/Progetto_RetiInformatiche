#include "libshared.h"
#include "libserver.h"


trivia trivia_set [QUIZ_NUMBER];
player* players;
int* player_counter;

pthread_mutex_t player_list_mutex;

void refresh_screen()
{
	char* all_players = get_target_players(-1, ANY);
	char* themes = get_themes();
	int i;
	
	system("clear");
	
	printf(	"        Trivia Quiz		\n"
			"#-------------------------#\n"
			"Temi:						\n"
			"%s							\r"
			"#-------------------------#\n"
			"\nPartecipanti (%d)		\n"
			"%s							\n", themes, *player_counter, all_players);

	for (i = 0; i < QUIZ_NUMBER; ++i) {
		char* scoreboard = get_scoreboard(i);

		printf(	"Classifica %s				\n"
				"%s							\n", trivia_set[i].theme, scoreboard);	

		free(scoreboard);
	}

	for (i = 0; i < QUIZ_NUMBER; ++i) {
		char* target_players = get_target_players(i, DONE);

		printf(	"Quiz %s completato			\n"
				"%s							\n", trivia_set[i].theme, target_players);

		free(target_players);
	}

	printf(	"#-------------------------#\n");	

	free(all_players);
	free(themes);
}

void* handle_client(void* socket_pointer);

int main()
{	
	struct sockaddr_in my_addr;
	pthread_t tr;
	int i, ret;
	int server_sock, client_sock, addr_len = sizeof(my_addr);
	
	players = NULL;

	player_counter = (int*)malloc(sizeof(int));
	check_errors(player_counter, MALLOC);

	*player_counter = 0;

	ret = pthread_mutex_init(&player_list_mutex, 0);
	check_errors(&ret, MUTEX_INIT);

	for (i = 0; i < QUIZ_NUMBER; ++i) {
		char file_path [MAX_FILEPATH_LENGHT];
		ret = sprintf(file_path, "./quiz/quiz%d.txt", i);
		check_errors(&ret, SPRINTF);

		trivia_init(&trivia_set[i], file_path);
	}
	
	server_sock = socket(AF_INET, SOCK_STREAM, 0);
	check_errors(&server_sock, SOCKET);
	
	my_addr.sin_family = AF_INET;
	my_addr.sin_port = htons(PORT);
	inet_pton(AF_INET, "127.0.0.1", &my_addr.sin_addr);

	ret = bind(server_sock, (struct sockaddr*) &my_addr, addr_len);
	check_errors(&ret, BIND);

	ret = listen(server_sock, MAX_WAITING_PLAYERS);	
	check_errors(&ret, LISTEN);
	
	refresh_screen();

	for (;;)
	{
		client_sock = accept(server_sock, (struct sockaddr*) &my_addr, (socklen_t*) &addr_len);
		check_errors(&ret, ACCEPT);

		ret = pthread_create(&tr, NULL, handle_client, &client_sock);
		check_errors(&ret, PTHREAD_CREATE);
	}

	return 0;
}


void* handle_client(void* socket_pointer)
{
	/*
	char error_msg[MAX_ERRORMSG_LENGHT];
	char username[MAX_USERNAME_LENGHT];
	char* themes = get_themes();
	int theme_chioce, socket = *((int*)socket_pointer);
	int i, ret = 0;
	
	do {
		my_recv(socket, &username, MAX_USERNAME_LENGHT);

		ret = register_player(username);
		if (ret < 0) {
			sprintf(error_msg, "username giá in uso\n");
			my_send(socket, error_msg, strlen(error_msg) + 1);
		}
	} while (ret < 0);

	my_send(socket, themes, strlen(themes) + 1);

	do {
		my_recv(socket, &theme_chioce, sizeof(int));

		if ((theme_chioce <= 0) || (theme_chioce >= QUIZ_NUMBER)) {
			sprintf(error_msg, "tema non valido\n");
			my_send(socket, error_msg, strlen(error_msg) + 1);
		}
	} while((theme_chioce <= 0) || (theme_chioce >= QUIZ_NUMBER));

	
	for (i = 0; i < QUESTION_NUMBER; ++i) {

		char answer[MAX_FILELINE_LENGHT];
		char* question = get_question(theme_chioce, i);
		char* scoreboard;
		
		my_send(socket, question, strlen(question) + 1);
		my_recv(socket, answer, MAX_FILELINE_LENGHT);


		if (strcmp(answer, "show score") == 0) {
			scoreboard = get_scoreboard(theme_chioce);

			my_send(socket, scoreboard, strlen(scoreboard) + 1);
			--i;
			continue;
		}

		if (strcmp(answer, "endquiz") == 0) {
			// disconnetti giocatore
		}

		
	}
	*/
	return NULL;
}

