#ifndef QUIZ_H
#define QUIZ_H

#include "../libshared/shared_constants.h"
#include "../libshared/utils.h"
#include "server_constants.h"

#include "player.h"


typedef struct {
    char theme[MAX_LINE_LEN];
    char questions[QUESTION_COUNT][MAX_LINE_LEN];
    char answers[QUESTION_COUNT][MAX_LINE_LEN];
} quiz;


void quiz_load(quiz* q, const char* path);
char* quiz_filter_by_state(player*, qstate);
char* quiz_fetch_theme(int theme_id);
char* quiz_fetch_question(int theme_id, int question_index);
char* quiz_fetch_answer(int theme_id, int question_index);

#endif 


