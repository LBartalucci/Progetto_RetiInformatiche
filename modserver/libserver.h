#include "../modshared/libshared.h"

#define QUIZ_COUNT 3
#define QUESTION_COUNT 5

#define MAX_PATH_LEN 32

#define MAX_PLAYERS_ONLINE 8

typedef enum { QUIZ_NEW, QUIZ_ACTIVE, QUIZ_DONE, QUIZ_ANY } qstate;

typedef struct {
    char theme[MAX_LINE_LEN];
    char questions[QUESTION_COUNT][MAX_LINE_LEN];
    char answers[QUESTION_COUNT][MAX_LINE_LEN];
} quiz;

typedef struct {
    qstate state; 
    int score;    
} qinfo;

typedef struct player {
    char name[MAX_NAME_LEN];
    qinfo quiz_states[QUIZ_COUNT];
    struct player* next;
} player;


void trivia_init();

player* player_create(char*);
player* player_login(char*);
void player_start_quiz(player*, int);
void player_stop_quiz(player*, int);
void player_update_score(player*, int, int);
void player_logout(player*);

void quiz_load(quiz*, const char*);
char* quiz_fetch_question(int, int);
char* quiz_fetch_answer(int, int);

char* quiz_filter_by_state(player*, qstate);
char* player_filter_by_state(int, qstate);
char* player_generate_scoreboard(int);


