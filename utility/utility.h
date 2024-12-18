#include <string.h>
#include <stdlib.h>

#define MAX_ONLINE_PLAYERS 8
#define MAX_USERNAME_LENGHT 32
#define MAX_ERROR_LENGHT 32

#define PORT 5678
#define MAX_WAITING_PLAYERS 8

#define MAX_LINE_LENGHT 64
#define MAX_PATH_LENGHT 24
#define MAX_QUIZ_NUMBER 3
#define MAX_ANSWER_NUMBER 5
#define MAX_QUESTION_NUMBER 5

#define MAX_STANDINGS_LENGHT 2 + MAX_USERNAME_LENGHT + 1 + 2 + 1

void remove_carriage_return(char*);