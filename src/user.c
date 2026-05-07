#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "user.h"
#include "platform.h"
#include "log.h"

// 문자열 끝의 줄바꿈 문자 제거함
static void trim_newline(char *str)
{
    size_t len = strlen(str);

    if (len > 0 && str[len - 1] == '\n')
        str[len - 1] = '\0';
}

// 사용자에게 문자열 입력받음
static void input_string(const char *prompt, char *buffer, int size)
{
    printf("%s", prompt);

    if (fgets(buffer, size, stdin) != NULL)
        trim_newline(buffer);
}

// 같은 ID의 사용자 존재 여부 확인함
static int user_exists(const char *id)
{
    FILE *fp = fopen(USERS_FILE, "r");
    char line[MAX_LINE_LEN];
    char file_id[MAX_ID_LEN];
    char file_pw[MAX_PW_LEN];
    char file_path[MAX_PATH_LEN];

    if (fp == NULL)
        return 0;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (sscanf(line, "%49s %99s %259[^\n]", file_id, file_pw, file_path) == 3)
        {
            if (strcmp(file_id, id) == 0)
            {
                fclose(fp);
                return 1;
            }
        }
    }

    fclose(fp);
    return 0;
}

// 새 사용자 등록하고 사용자별 폴더와 로그 파일 만듦
int sign_up(void)
{
    FILE *fp;
    User user;
    char user_backup_path[MAX_PATH_LEN];
    char user_log_path[MAX_PATH_LEN];

    input_string("ID: ", user.id, sizeof(user.id));
    input_string("Password: ", user.password, sizeof(user.password));
    input_string("Backup target path: ", user.backup_path, sizeof(user.backup_path));

    if (strlen(user.id) == 0 || strlen(user.password) == 0 || strlen(user.backup_path) == 0)
    {
        printf("The input value must not be empty.\n");
        return 0;
    }

    if (user_exists(user.id))
    {
        printf("This ID already exists.\n");
        return 0;
    }

    fp = fopen(USERS_FILE, "a");
    if (fp == NULL)
    {
        printf("Cannot open account information file.\n");
        return 0;
    }

    fprintf(fp, "%s %s %s\n", user.id, user.password, user.backup_path);
    fclose(fp);

    snprintf(user_backup_path, sizeof(user_backup_path), "%s/%s", BACKUP_ROOT, user.id);
    if (!directory_exists(user_backup_path))
        make_directory(user_backup_path);

    snprintf(user_log_path, sizeof(user_log_path), "%s/%s.log", LOG_ROOT, user.id);
    if (!file_exists(user_log_path))
    {
        fp = fopen(user_log_path, "w");
        if (fp != NULL)
            fclose(fp);
    }

    write_system_log("sign_up", "success");
    write_user_log(user.id, "sign_up", "success");

    printf("Your registration is complete.\n");
    return 1;
}

// 입력한 ID와 비밀번호로 로그인함
int login(Session *session)
{
    FILE *fp;
    char line[MAX_LINE_LEN];
    char input_id[MAX_ID_LEN];
    char input_pw[MAX_PW_LEN];
    char file_id[MAX_ID_LEN];
    char file_pw[MAX_PW_LEN];
    char file_path[MAX_PATH_LEN];

    input_string("ID: ", input_id, sizeof(input_id));
    input_string("Password: ", input_pw, sizeof(input_pw));

    fp = fopen(USERS_FILE, "r");
    if (fp == NULL)
    {
        printf("Cannot open account information file.\n");
        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (sscanf(line, "%49s %99s %259[^\n]", file_id, file_pw, file_path) == 3)
        {
            if (strcmp(file_id, input_id) == 0 && strcmp(file_pw, input_pw) == 0)
            {
                session->is_logged_in = 1;
                strcpy(session->current_user.id, file_id);
                strcpy(session->current_user.password, file_pw);
                strcpy(session->current_user.backup_path, file_path);

                fclose(fp);
                printf("Login successful\n");
                write_user_log(session->current_user.id, "login", "success");
                return 1;
            }
        }
    }

    fclose(fp);
    printf("Login failed\n");
    write_system_log("login", "failed");
    return 0;
}

// 현재 사용자 로그아웃함
void logout(Session *session)
{
    if (session->is_logged_in)
        write_user_log(session->current_user.id, "logout", "success");

    session->is_logged_in = 0;
    memset(&session->current_user, 0, sizeof(User));

    printf("You have been logged out.\n");
}

// 현재 사용자 비밀번호 변경함
int change_password(Session *session)
{
    FILE *fp;
    FILE *temp_fp;
    char line[MAX_LINE_LEN];
    char file_id[MAX_ID_LEN];
    char file_pw[MAX_PW_LEN];
    char file_path[MAX_PATH_LEN];
    char new_pw[MAX_PW_LEN];
    int updated = 0;

    input_string("New password: ", new_pw, sizeof(new_pw));

    fp = fopen(USERS_FILE, "r");
    temp_fp = fopen("data/users_temp.txt", "w");

    if (fp == NULL || temp_fp == NULL)
    {
        printf("File processing error\n");

        if (fp)
            fclose(fp);
        if (temp_fp)
            fclose(temp_fp);

        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (sscanf(line, "%49s %99s %259[^\n]", file_id, file_pw, file_path) == 3)
        {
            if (strcmp(file_id, session->current_user.id) == 0)
            {
                fprintf(temp_fp, "%s %s %s\n", file_id, new_pw, file_path);
                strcpy(session->current_user.password, new_pw);
                updated = 1;
            }
            else
            {
                fprintf(temp_fp, "%s %s %s\n", file_id, file_pw, file_path);
            }
        }
    }

    fclose(fp);
    fclose(temp_fp);

    remove(USERS_FILE);
    rename("data/users_temp.txt", USERS_FILE);

    if (updated)
    {
        printf("The password has been changed.\n");
        write_user_log(session->current_user.id, "change_password", "success");
    }
    else
    {
        printf("Password change failed\n");
        write_user_log(session->current_user.id, "change_password", "failed");
    }

    return updated;
}

// 현재 사용자 백업 대상 경로 변경함
int change_backup_path(Session *session)
{
    FILE *fp;
    FILE *temp_fp;
    char line[MAX_LINE_LEN];
    char file_id[MAX_ID_LEN];
    char file_pw[MAX_PW_LEN];
    char file_path[MAX_PATH_LEN];
    char new_path[MAX_PATH_LEN];
    int updated = 0;

    input_string("New backup destination path: ", new_path, sizeof(new_path));

    fp = fopen(USERS_FILE, "r");
    temp_fp = fopen("data/users_temp.txt", "w");

    if (fp == NULL || temp_fp == NULL)
    {
        printf("File processing error\n");

        if (fp)
            fclose(fp);
        if (temp_fp)
            fclose(temp_fp);

        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (sscanf(line, "%49s %99s %259[^\n]", file_id, file_pw, file_path) == 3)
        {
            if (strcmp(file_id, session->current_user.id) == 0)
            {
                fprintf(temp_fp, "%s %s %s\n", file_id, file_pw, new_path);
                strcpy(session->current_user.backup_path, new_path);
                updated = 1;
            }
            else
            {
                fprintf(temp_fp, "%s %s %s\n", file_id, file_pw, file_path);
            }
        }
    }

    fclose(fp);
    fclose(temp_fp);

    remove(USERS_FILE);
    rename("data/users_temp.txt", USERS_FILE);

    if (updated)
    {
        printf("The backup target path has been changed.\n");
        write_user_log(session->current_user.id, "change_backup_path", "success");
    }
    else
    {
        printf("Path change failed\n");
        write_user_log(session->current_user.id, "change_backup_path", "failed");
    }

    return updated;
}

// 현재 사용자 계정 삭제함
int delete_account(Session *session)
{
    FILE *fp;
    FILE *temp_fp;
    char line[MAX_LINE_LEN];
    char file_id[MAX_ID_LEN];
    char file_pw[MAX_PW_LEN];
    char file_path[MAX_PATH_LEN];
    char confirm[10];
    int deleted = 0;
    char deleted_user_id[MAX_ID_LEN];
    char user_backup_path[MAX_PATH_LEN];
    char user_log_path[MAX_PATH_LEN];

    strcpy(deleted_user_id, session->current_user.id);

    input_string("Are you sure you want to withdraw your account? (y/n): ", confirm, sizeof(confirm));

    if (strcmp(confirm, "y") != 0 && strcmp(confirm, "Y") != 0)
    {
        printf("Account withdrawal has been cancelled.\n");
        return 0;
    }

    fp = fopen(USERS_FILE, "r");
    temp_fp = fopen("data/users_temp.txt", "w");

    if (fp == NULL || temp_fp == NULL)
    {
        printf("File processing error\n");

        if (fp)
            fclose(fp);
        if (temp_fp)
            fclose(temp_fp);

        return 0;
    }

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (sscanf(line, "%49s %99s %259[^\n]", file_id, file_pw, file_path) == 3)
        {
            if (strcmp(file_id, session->current_user.id) == 0)
            {
                deleted = 1;
                continue;
            }

            fprintf(temp_fp, "%s %s %s\n", file_id, file_pw, file_path);
        }
    }

    fclose(fp);
    fclose(temp_fp);

    remove(USERS_FILE);
    rename("data/users_temp.txt", USERS_FILE);

    if (deleted)
    {
        snprintf(user_backup_path, sizeof(user_backup_path), "%s/%s", BACKUP_ROOT, deleted_user_id);
        if (directory_exists(user_backup_path))
            remove_directory_recursive(user_backup_path);

        write_system_log("delete_account", "success");
        printf("Account information has been deleted.\n");

        logout(session);

        snprintf(user_log_path, sizeof(user_log_path), "%s/%s.log", LOG_ROOT, deleted_user_id);
        if (file_exists(user_log_path))
            remove(user_log_path);

        return 1;
    }

    printf("Account withdrawal failed.\n");
    return 0;
}
