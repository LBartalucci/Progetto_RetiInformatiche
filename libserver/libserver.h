#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include "libshared/utils.h"
#include "server_constants.h"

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


void quiz_load(quiz*, const char*);
player* player_create(const char*);

char* quiz_list_themes(const player*, qstate);
char* quiz_list_players(int, qstate);

const char* quiz_fetch_question(int, int);
const char* quiz_fetch_answer(int, int);

char* quiz_generate_scoreboard(int);
