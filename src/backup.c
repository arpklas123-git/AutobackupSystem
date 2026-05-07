#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif
#include "backup.h"
#include "platform.h"
#include "log.h"

#define WORK_PATH_LEN 1024

// 두 경로를 하나의 경로로 합침
static void join_path(char *buffer, int size, const char *left, const char *right)
{
    snprintf(buffer, size, "%s/%s", left, right);
}

// 백업 state 구조체 초기화함
static void init_backup_state(BackupState *state)
{
    if (state == NULL)
        return;

    state->count = 0;
}

// state 목록에 파일 상태 하나 추가함
static int add_file_state(BackupState *state, const char *file_path, long modified_time, long file_size)
{
    if (state == NULL || file_path == NULL)
        return 0;

    if (state->count >= MAX_STATE_FILES)
        return 0;

    snprintf(state->files[state->count].file_path, sizeof(state->files[state->count].file_path), "%s", file_path);
    state->files[state->count].modified_time = modified_time;
    state->files[state->count].file_size = file_size;
    state->count++;

    return 1;
}

// 문자열 입력받고 끝의 줄바꿈 제거함
static void input_string(const char *prompt, char *buffer, int size)
{
    size_t len;

    printf("%s", prompt);
    if (fgets(buffer, size, stdin) == NULL)
    {
        buffer[0] = '\0';
        return;
    }

    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n')
        buffer[len - 1] = '\0';
}

// 원본 파일을 대상 파일로 복사함
int copy_file(const char *src_path, const char *dest_path)
{
    FILE *src;
    FILE *dest;
    char buffer[4096];
    size_t read_size;

    src = fopen(src_path, "rb");
    if (src == NULL)
        return 0;

    dest = fopen(dest_path, "wb");
    if (dest == NULL)
    {
        fclose(src);
        return 0;
    }

    while ((read_size = fread(buffer, 1, sizeof(buffer), src)) > 0)
    {
        if (fwrite(buffer, 1, read_size, dest) != read_size)
        {
            fclose(src);
            fclose(dest);
            return 0;
        }
    }

    fclose(src);
    fclose(dest);
    return 1;
}

// 현재 시간을 타임스탬프 문자열로 만듦
void make_timestamp(char *buffer, int size)
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);

    if (tm_info == NULL)
    {
        snprintf(buffer, size, "unknown_time");
        return;
    }

    strftime(buffer, size, "%Y%m%d_%H%M%S", tm_info);
}

// 사용자 백업 폴더 아래에 타임스탬프 폴더 만듦
int create_timestamp_backup_folder(const char *user_id, char *backup_folder_path, int size)
{
    char user_backup_path[MAX_PATH_LEN];
    char timestamp[30];

    snprintf(user_backup_path, sizeof(user_backup_path), "%s/%s", BACKUP_ROOT, user_id);
    if (!directory_exists(user_backup_path) && make_directory(user_backup_path) != 0)
        return 0;

    make_timestamp(timestamp, sizeof(timestamp));
    snprintf(backup_folder_path, size, "%s/%s", user_backup_path, timestamp);

    return make_directory(backup_folder_path) == 0;
}

// 사용자 state 파일 경로 만듦
void make_state_file_path(const char *user_id, char *state_file_path, int size)
{
    snprintf(state_file_path, size, "%s/%s/state.txt", BACKUP_ROOT, user_id);
}

// 저장된 state 파일 읽어옴
int load_backup_state(const char *user_id, BackupState *state)
{
    FILE *fp;
    char state_file_path[MAX_PATH_LEN];
    char line[WORK_PATH_LEN];
    char file_path[MAX_PATH_LEN];
    long modified_time;
    long file_size;

    init_backup_state(state);
    make_state_file_path(user_id, state_file_path, sizeof(state_file_path));

    fp = fopen(state_file_path, "r");
    if (fp == NULL)
        return 0;

    while (fgets(line, sizeof(line), fp) != NULL)
    {
        if (sscanf(line, "%259[^|]|%ld|%ld", file_path, &modified_time, &file_size) == 3)
        {
            if (!add_file_state(state, file_path, modified_time, file_size))
                break;
        }
    }

    fclose(fp);
    return 1;
}

// 현재 state 정보를 파일로 저장함
int save_backup_state(const char *user_id, const BackupState *state)
{
    FILE *fp;
    char user_backup_path[MAX_PATH_LEN];
    char state_file_path[MAX_PATH_LEN];
    int i;

    if (state == NULL)
        return 0;

    snprintf(user_backup_path, sizeof(user_backup_path), "%s/%s", BACKUP_ROOT, user_id);
    if (!directory_exists(user_backup_path) && make_directory(user_backup_path) != 0)
        return 0;

    make_state_file_path(user_id, state_file_path, sizeof(state_file_path));

    fp = fopen(state_file_path, "w");
    if (fp == NULL)
        return 0;

    for (i = 0; i < state->count; i++)
    {
        fprintf(fp, "%s|%ld|%ld\n",
                state->files[i].file_path,
                state->files[i].modified_time,
                state->files[i].file_size);
    }

    fclose(fp);
    return 1;
}

// 폴더를 재귀적으로 스캔해 state 정보 채움
static int scan_backup_state_recursive(const char *target_path, BackupState *state)
{
#ifdef _WIN32
    WIN32_FIND_DATAA data;
    HANDLE handle;
    char search_path[WORK_PATH_LEN];
    char child_path[WORK_PATH_LEN];

    snprintf(search_path, sizeof(search_path), "%s/*", target_path);
    handle = FindFirstFileA(search_path, &data);
    if (handle == INVALID_HANDLE_VALUE)
        return 0;

    do
    {
        if (strcmp(data.cFileName, ".") == 0 || strcmp(data.cFileName, "..") == 0)
            continue;

        join_path(child_path, sizeof(child_path), target_path, data.cFileName);

        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            if (!scan_backup_state_recursive(child_path, state))
            {
                FindClose(handle);
                return 0;
            }
        }
        else
        {
            struct stat st;

            if (stat(child_path, &st) == 0)
            {
                if (!add_file_state(state, child_path, (long)st.st_mtime, (long)st.st_size))
                {
                    FindClose(handle);
                    return 0;
                }
            }
        }
    } while (FindNextFileA(handle, &data));

    FindClose(handle);
    return 1;
#else
    DIR *dir;
    struct dirent *entry;
    char child_path[WORK_PATH_LEN];

    dir = opendir(target_path);
    if (dir == NULL)
        return 0;

    while ((entry = readdir(dir)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        join_path(child_path, sizeof(child_path), target_path, entry->d_name);

        if (directory_exists(child_path))
        {
            if (!scan_backup_state_recursive(child_path, state))
            {
                closedir(dir);
                return 0;
            }
        }
        else
        {
            struct stat st;

            if (stat(child_path, &st) == 0)
            {
                if (!add_file_state(state, child_path, (long)st.st_mtime, (long)st.st_size))
                {
                    closedir(dir);
                    return 0;
                }
            }
        }
    }

    closedir(dir);
    return 1;
#endif
}

// 백업 대상 폴더의 현재 state 만듦
int scan_backup_state(const char *target_path, BackupState *state)
{
    if (target_path == NULL || state == NULL)
        return 0;

    init_backup_state(state);

    if (!directory_exists(target_path))
        return 0;

    return scan_backup_state_recursive(target_path, state);
}

// 폴더 전체를 재귀적으로 복사함
static int copy_directory_recursive(const char *src_dir, const char *dest_dir)
{
#ifdef _WIN32
    WIN32_FIND_DATAA data;
    HANDLE handle;
    char search_path[WORK_PATH_LEN];
    char src_path[WORK_PATH_LEN];
    char dest_path[WORK_PATH_LEN];

    snprintf(search_path, sizeof(search_path), "%s/*", src_dir);
    handle = FindFirstFileA(search_path, &data);
    if (handle == INVALID_HANDLE_VALUE)
        return 0;

    do
    {
        if (strcmp(data.cFileName, ".") == 0 || strcmp(data.cFileName, "..") == 0)
            continue;

        join_path(src_path, sizeof(src_path), src_dir, data.cFileName);
        join_path(dest_path, sizeof(dest_path), dest_dir, data.cFileName);

        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            if (!directory_exists(dest_path) && make_directory(dest_path) != 0)
            {
                FindClose(handle);
                return 0;
            }

            if (!copy_directory_recursive(src_path, dest_path))
            {
                FindClose(handle);
                return 0;
            }
        }
        else if (!copy_file(src_path, dest_path))
        {
            FindClose(handle);
            return 0;
        }
    } while (FindNextFileA(handle, &data));

    FindClose(handle);
    return 1;
#else
    DIR *dir;
    struct dirent *entry;
    char src_path[WORK_PATH_LEN];
    char dest_path[WORK_PATH_LEN];

    dir = opendir(src_dir);
    if (dir == NULL)
        return 0;

    while ((entry = readdir(dir)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        join_path(src_path, sizeof(src_path), src_dir, entry->d_name);
        join_path(dest_path, sizeof(dest_path), dest_dir, entry->d_name);

        if (directory_exists(src_path))
        {
            if (!directory_exists(dest_path) && make_directory(dest_path) != 0)
            {
                closedir(dir);
                return 0;
            }

            if (!copy_directory_recursive(src_path, dest_path))
            {
                closedir(dir);
                return 0;
            }
        }
        else if (!copy_file(src_path, dest_path))
        {
            closedir(dir);
            return 0;
        }
    }

    closedir(dir);
    return 1;
#endif
}

// 현재 로그인한 사용자 백업 즉시 실행함
int backup_now(Session *session)
{
    char backup_folder_path[MAX_PATH_LEN];
    BackupState current_state;

    if (session == NULL || !session->is_logged_in)
        return 0;

    if (!directory_exists(session->current_user.backup_path))
    {
        printf("Backup target directory does not exist.\n");
        write_user_log(session->current_user.id, "backup_now", "failed: target directory missing");
        return 0;
    }

    if (!create_timestamp_backup_folder(session->current_user.id, backup_folder_path, sizeof(backup_folder_path)))
    {
        printf("Cannot create backup folder.\n");
        write_user_log(session->current_user.id, "backup_now", "failed: backup folder create error");
        return 0;
    }

    if (!copy_directory_recursive(session->current_user.backup_path, backup_folder_path))
    {
        printf("Backup failed while copying files.\n");
        write_user_log(session->current_user.id, "backup_now", "failed: copy error");
        return 0;
    }

    if (scan_backup_state(session->current_user.backup_path, &current_state))
    {
        if (!save_backup_state(session->current_user.id, &current_state))
            write_user_log(session->current_user.id, "save_state", "failed");
    }
    else
    {
        write_user_log(session->current_user.id, "scan_state", "failed");
    }

    printf("Backup complete: %s\n", backup_folder_path);
    write_user_log(session->current_user.id, "backup_now", "success");
    return 1;
}

// 현재 사용자 백업 목록 출력함
int list_backups(Session *session)
{
    char user_backup_path[MAX_PATH_LEN];
    int count = 0;

    if (session == NULL || !session->is_logged_in)
        return 0;

    snprintf(user_backup_path, sizeof(user_backup_path), "%s/%s", BACKUP_ROOT, session->current_user.id);

    if (!directory_exists(user_backup_path))
    {
        printf("No backup folder exists for this user.\n");
        return 0;
    }

    printf("\nBackup list for %s\n", session->current_user.id);
    printf("------------------------------------\n");

#ifdef _WIN32
    {
        WIN32_FIND_DATAA data;
        HANDLE handle;
        char search_path[WORK_PATH_LEN];

        snprintf(search_path, sizeof(search_path), "%s/*", user_backup_path);
        handle = FindFirstFileA(search_path, &data);
        if (handle == INVALID_HANDLE_VALUE)
            return 0;

        do
        {
            if (strcmp(data.cFileName, ".") == 0 || strcmp(data.cFileName, "..") == 0)
                continue;

            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            {
                count++;
                printf("%d. %s\n", count, data.cFileName);
            }
        } while (FindNextFileA(handle, &data));

        FindClose(handle);
    }
#else
    {
        DIR *dir = opendir(user_backup_path);
        struct dirent *entry;
        char full_path[WORK_PATH_LEN];

        if (dir == NULL)
            return 0;

        while ((entry = readdir(dir)) != NULL)
        {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;

            join_path(full_path, sizeof(full_path), user_backup_path, entry->d_name);
            if (directory_exists(full_path))
            {
                count++;
                printf("%d. %s\n", count, entry->d_name);
            }
        }

        closedir(dir);
    }
#endif

    if (count == 0)
        printf("No backups found.\n");

    return count;
}

// 선택한 백업 폴더를 백업 대상 경로로 복구함
int restore_backup(Session *session)
{
    char backup_name[100];
    char source_path[MAX_PATH_LEN];
    char confirm[10];

    if (session == NULL || !session->is_logged_in)
        return 0;

    if (list_backups(session) == 0)
        return 0;

    input_string("Backup folder name to restore: ", backup_name, sizeof(backup_name));
    if (strlen(backup_name) == 0)
        return 0;

    snprintf(source_path, sizeof(source_path), "%s/%s/%s", BACKUP_ROOT, session->current_user.id, backup_name);
    if (!directory_exists(source_path))
    {
        printf("Selected backup does not exist.\n");
        return 0;
    }

    input_string("Restore into current target directory? Existing files can be overwritten. (y/n): ", confirm, sizeof(confirm));
    if (strcmp(confirm, "y") != 0 && strcmp(confirm, "Y") != 0)
    {
        printf("Restore cancelled.\n");
        return 0;
    }

    if (!directory_exists(session->current_user.backup_path) && make_directory(session->current_user.backup_path) != 0)
    {
        printf("Cannot create restore target directory.\n");
        return 0;
    }

    if (!copy_directory_recursive(source_path, session->current_user.backup_path))
    {
        printf("Restore failed.\n");
        write_user_log(session->current_user.id, "restore_backup", "failed");
        return 0;
    }

    printf("Restore complete.\n");
    write_user_log(session->current_user.id, "restore_backup", "success");
    return 1;
}

// 선택한 백업 폴더 삭제함
int delete_backup(Session *session)
{
    char backup_name[100];
    char backup_path[MAX_PATH_LEN];
    char confirm[10];

    if (session == NULL || !session->is_logged_in)
        return 0;

    if (list_backups(session) == 0)
        return 0;

    input_string("Backup folder name to delete: ", backup_name, sizeof(backup_name));
    if (strlen(backup_name) == 0)
        return 0;

    snprintf(backup_path, sizeof(backup_path), "%s/%s/%s", BACKUP_ROOT, session->current_user.id, backup_name);
    if (!directory_exists(backup_path))
    {
        printf("Selected backup does not exist.\n");
        return 0;
    }

    input_string("Delete this backup permanently? (y/n): ", confirm, sizeof(confirm));
    if (strcmp(confirm, "y") != 0 && strcmp(confirm, "Y") != 0)
    {
        printf("Delete cancelled.\n");
        return 0;
    }

    if (remove_directory_recursive(backup_path) != 0)
    {
        printf("Backup delete failed.\n");
        write_user_log(session->current_user.id, "delete_backup", "failed");
        return 0;
    }

    printf("Backup deleted.\n");
    write_user_log(session->current_user.id, "delete_backup", "success");
    return 1;
}
