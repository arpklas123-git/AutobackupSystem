#include <stdio.h>
#include <time.h>
#include "log.h"

// 로그에 사용할 현재 시간 문자열 만듦
static void make_log_time(char *buffer, int size)
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);

    if (tm_info == NULL)
    {
        snprintf(buffer, size, "unknown-time");
        return;
    }

    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

// 지정한 로그 파일에 한 줄 추가함
static void append_log_line(const char *path, const char *user_id, const char *action, const char *result)
{
    FILE *fp;
    char time_text[30];

    fp = fopen(path, "a");
    if (fp == NULL)
        return;

    make_log_time(time_text, sizeof(time_text));

    if (user_id != NULL)
        fprintf(fp, "[%s] user=%s action=%s result=%s\n", time_text, user_id, action, result);
    else
        fprintf(fp, "[%s] action=%s result=%s\n", time_text, action, result);

    fclose(fp);
}

// 시스템 로그 파일에 작업 결과 기록함
void write_system_log(const char *action, const char *result)
{
    append_log_line("data/logs/system.log", NULL, action, result);
}

// 사용자별 로그 파일에 작업 결과 기록함
void write_user_log(const char *user_id, const char *action, const char *result)
{
    char path[MAX_PATH_LEN];

    snprintf(path, sizeof(path), "%s/%s.log", LOG_ROOT, user_id);
    append_log_line(path, user_id, action, result);
}
