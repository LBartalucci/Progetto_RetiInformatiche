#ifndef PLAYER_H
#define PLAYER_H

#include "../libshared/shared_constants.h"
#include "../libshared/libshared.h"
#include "server_constants.h"



typedef enum { QUIZ_NEW, QUIZ_ACTIVE, QUIZ_DONE, QUIZ_ANY } qstate;


typedef struct {
    qstate state; 
    int score;    
} qinfo;

typedef struct player {
    char name[MAX_NAME_LEN];
    qinfo quiz_states[QUIZ_COUNT];
    struct player* next;
} player;


player* player_create(char*);
player* player_login(char*);
void player_start_quiz(player*, int);
void player_stop_quiz(player*, int);
void player_update_score(player*, int, int);
void player_logout(player*);
char* player_filter_by_state(int, qstate);
char* player_generate_scoreboard(int);

#endif
