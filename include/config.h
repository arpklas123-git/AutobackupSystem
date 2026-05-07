#ifndef CONFIG_H
#define CONFIG_H

#define MAX_ID_LEN 50
#define MAX_PW_LEN 100
#define MAX_PATH_LEN 260
#define MAX_LINE_LEN 512

#define USERS_FILE "data/users.txt"
#define BACKUP_ROOT "data/backup"
#define LOG_ROOT    "data/logs"

// 사용자 계정 정보 저장함
typedef struct {
    char id[MAX_ID_LEN];
    char password[MAX_PW_LEN];
    char backup_path[MAX_PATH_LEN];
} User;

// 현재 로그인 상태 저장함
typedef struct {
    int is_logged_in;
    User current_user;
} Session;

#endif
