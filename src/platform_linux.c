#ifndef _WIN32

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "platform.h"

// Linux에서 폴더 존재 여부 확인함
int directory_exists(const char *path)
{
    struct stat st;

    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode));
}

// Linux에서 폴더 생성함
int make_directory(const char *path)
{
    if (directory_exists(path))
        return 0;

    return mkdir(path, 0755);
}

// Linux에서 파일 존재 여부 확인함
int file_exists(const char *path)
{
    struct stat st;

    return (stat(path, &st) == 0 && S_ISREG(st.st_mode));
}

// Linux에서 폴더와 내부 내용 재귀적으로 삭제함
int remove_directory_recursive(const char *path)
{
    DIR *dir;
    struct dirent *entry;
    char child_path[512];

    dir = opendir(path);
    if (dir == NULL)
        return -1;

    while ((entry = readdir(dir)) != NULL)
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        snprintf(child_path, sizeof(child_path), "%s/%s", path, entry->d_name);

        if (directory_exists(child_path))
            remove_directory_recursive(child_path);
        else
            remove(child_path);
    }

    closedir(dir);
    return rmdir(path);
}

// Linux에서 지정한 초만큼 대기함
void sleep_seconds(int sec)
{
    sleep(sec);
}

#endif
