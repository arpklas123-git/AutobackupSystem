#ifndef BACKUP_H
#define BACKUP_H

#include "config.h"

#define MAX_STATE_FILES 1000

// 파일 하나의 상태 정보 저장함
typedef struct {
    char file_path[MAX_PATH_LEN];
    long modified_time;
    long file_size;
} FileState;

// 사용자 백업 대상 전체 파일 상태 저장함
typedef struct {
    FileState files[MAX_STATE_FILES];
    int count;
} BackupState;

// 파일 하나 복사함
int copy_file(const char *src_path, const char *dest_path);

// 현재 시간을 백업 폴더 이름 문자열로 만듦
void make_timestamp(char *buffer, int size);

// 사용자별 타임스탬프 백업 폴더 생성함
int create_timestamp_backup_folder(const char *user_id, char *backup_folder_path, int size);

// 사용자별 state 파일 경로 만듦
void make_state_file_path(const char *user_id, char *state_file_path, int size);

// 저장된 state 파일 읽어옴
int load_backup_state(const char *user_id, BackupState *state);

// 현재 state 정보를 파일로 저장함
int save_backup_state(const char *user_id, const BackupState *state);

// 백업 대상 폴더 스캔해서 state 정보 만듦
int scan_backup_state(const char *target_path, BackupState *state);

// 즉시 백업 실행함
int backup_now(Session *session);

// 사용자 백업 목록 출력함
int list_backups(Session *session);

// 선택한 백업 복구함
int restore_backup(Session *session);

// 선택한 백업 삭제함
int delete_backup(Session *session);

#endif
