#define QUIZ_COUNT 3
#define QUESTION_COUNT 5
#define MAX_LINE_LEN 64
#define MAX_NAME_LEN 32
#define MAX_PLAYERS_ONLINE 8
#define MAX_PLAYERS_WAITING 8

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


player* player_create(char*);
player* player_login(char*);
void player_start_quiz(player*, int);
void player_stop_quiz(player*, int);
void player_update_score(player*, int, int);
void player_logout(player*);

void quiz_load(quiz* q, const char* path);
char* quiz_fetch_theme(int theme_id);
char* quiz_fetch_question(int theme_id, int question_index);
char* quiz_fetch_answer(int theme_id, int question_index);

char* quiz_filter_by_state(player*, qstate);
char* player_filter_by_state(int, qstate);
char* player_generate_scoreboard(int);


