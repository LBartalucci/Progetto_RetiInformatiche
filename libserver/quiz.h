#include "libshared/shared_constants.h"
#include "server_constants.h"
#include "libshared/utils.h"

#include "player.h"


typedef struct {
    char theme[MAX_LINE_LEN];
    char questions[QUESTION_COUNT][MAX_LINE_LEN];
    char answers[QUESTION_COUNT][MAX_LINE_LEN];
} quiz;


void quiz_load(quiz* q, const char* path);
char *quiz_list_by_state(const player*, qstate);
const char* quiz_fetch_theme(int theme_id);
const char* quiz_fetch_question(int theme_id, int question_index);
const char* quiz_fetch_answer(int theme_id, int question_index);


