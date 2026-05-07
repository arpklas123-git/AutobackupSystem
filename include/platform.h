#ifndef PLATFORM_H
#define PLATFORM_H

// 폴더 존재 여부 확인함
int directory_exists(const char *path);

// 폴더 생성함
int make_directory(const char *path);

// 파일 존재 여부 확인함
int file_exists(const char *path);

// 폴더와 내부 내용 모두 삭제함
int remove_directory_recursive(const char *path);

// 지정한 초만큼 대기함
void sleep_seconds(int sec);

#endif
