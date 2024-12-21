#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>


#define QUIZ_NUMBER 3
#define QUESTION_NUMBER 5
#define PORT 5678

#define MAX_USERNAME_LENGHT 32
#define MAX_FILEPATH_LENGHT 32
#define MAX_FILELINE_LENGHT 64

#define MAX_ERRORMSG_LENGHT 64

#define MAX_ONLINE_PLAYERS 8
#define MAX_WAITING_PLAYERS 8


typedef enum {SOCKET, BIND, LISTEN, ACCEPT, SEND, RECV, SPRINTF, MALLOC, MUTEX_INIT, PTHREAD_CREATE} error_code;
typedef enum  {NEW, ONGOING, DONE, ANY} quiz_state;

typedef struct {
	char theme [MAX_FILELINE_LENGHT];
	char questions [QUESTION_NUMBER] [MAX_FILELINE_LENGHT];
	char answers [QUESTION_NUMBER] [MAX_FILELINE_LENGHT];
	FILE* fd;
} trivia;

typedef struct {
	quiz_state state;
	int score;
} quiz_info;

typedef struct player{
	char name [MAX_USERNAME_LENGHT];
	quiz_info quizzes [QUIZ_NUMBER];
	struct player* next;
} player;


void check_errors(void*, error_code);
void remove_carriage_return(char[]);

void trivia_init(trivia*, char[]);
int player_init(char[]);
char* get_themes();
char* get_target_players(int, quiz_state);
char* get_scoreboard(int);



 
