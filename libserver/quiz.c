#include "quiz.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>


extern quiz quizzes[QUIZ_COUNT];


void quiz_load(quiz *q, const char *path)
{
    FILE *file;
    int i;

    file = fopen(path, "r");

    fgets(q->theme, MAX_LINE_LEN, file);
    remove_carriage_return(q->theme);

    for (i = 0; i < QUESTION_COUNT; i++)
    {
        fgets(q->questions[i], MAX_LINE_LEN, file);
        remove_carriage_return(q->questions[i]);

        fgets(q->answers[i], MAX_LINE_LEN, file);
        remove_carriage_return(q->answers[i]);
    }

    fclose(file);
}

char *quiz_list_by_state(const player *p, qstate target_state)
{
    char *target_themes;
    int i, bytes_written = 0;

    target_themes = malloc(QUIZ_COUNT * (MAX_LINE_LEN + 6)); 

    for (i = 0; i < QUIZ_COUNT; ++i)
    {
        if ((p == NULL)  || (p->quiz_states[i].state == target_state))
        {
            int ret = snprintf(target_themes + bytes_written, "%d - %s\n", i + 1, quizzes[i].theme);
            bytes_written += ret;
        }
    }

    if (bytes_written == 0)
    {
        strcpy(target_themes, " ");
    }

    return target_themes;
}

const char *quiz_fetch_theme(int theme_id)
{
    return quizzes[theme_id].theme;
}

const char *quiz_fetch_question(int theme_id, int question_index)
{
    return quizzes[theme_id].questions[question_index];
}

const char *quiz_fetch_answer(int theme_id, int question_index)
{
    return quizzes[theme_id].answers[question_index];
}
