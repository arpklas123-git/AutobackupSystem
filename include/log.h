#ifndef LOG_H
#define LOG_H

#include "config.h"

// 시스템 로그 기록함
void write_system_log(const char *action, const char *result);

// 사용자별 로그 기록함
void write_user_log(const char *user_id, const char *action, const char *result);

#endif
