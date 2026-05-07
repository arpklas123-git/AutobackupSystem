#ifdef _WIN32

#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <direct.h>
#include "platform.h"

#define WORK_PATH_LEN 1024

// Windows에서 폴더 존재 여부 확인함
int directory_exists(const char *path)
{
    DWORD attr = GetFileAttributesA(path);

    return (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY));
}

// Windows에서 폴더 생성함
int make_directory(const char *path)
{
    if (directory_exists(path))
        return 0;

    return _mkdir(path);
}

// Windows에서 파일 존재 여부 확인함
int file_exists(const char *path)
{
    DWORD attr = GetFileAttributesA(path);

    return (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY));
}

// Windows에서 폴더와 내부 내용 재귀적으로 삭제함
int remove_directory_recursive(const char *path)
{
    WIN32_FIND_DATAA data;
    HANDLE handle;
    char search_path[WORK_PATH_LEN];
    char child_path[WORK_PATH_LEN];

    snprintf(search_path, sizeof(search_path), "%s/*", path);
    handle = FindFirstFileA(search_path, &data);

    if (handle != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (strcmp(data.cFileName, ".") == 0 || strcmp(data.cFileName, "..") == 0)
                continue;

            snprintf(child_path, sizeof(child_path), "%s/%s", path, data.cFileName);

            if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                remove_directory_recursive(child_path);
            else
                DeleteFileA(child_path);
        } while (FindNextFileA(handle, &data));

        FindClose(handle);
    }

    return RemoveDirectoryA(path) ? 0 : -1;
}

// Windows에서 지정한 초만큼 대기함
void sleep_seconds(int sec)
{
    Sleep(sec * 1000);
}

#endif
