#include "libshared/shared_constants.h"
#include "server_constants.h"
#include "libshared/utils.h"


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


player* player_create(const char* name);
void player_start_quiz(player*, int);
void player_stop_quiz(player*, int);
void player_update_score(player*, int, int);
char* player_list_by_state(int theme_id, qstate target_state);
char* player_generate_scoreboard(int theme_id);

