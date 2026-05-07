#include <stdio.h>
#include <string.h>
#include "config.h"
#include "menu.h"
#include "platform.h"
#include "log.h"

// 프로그램 실행에 필요한 기본 폴더와 파일 준비함
static void init_system(void)
{
    if (!directory_exists("data"))
        make_directory("data");

    if (!directory_exists(BACKUP_ROOT))
        make_directory(BACKUP_ROOT);

    if (!directory_exists(LOG_ROOT))
        make_directory(LOG_ROOT);

    if (!file_exists(USERS_FILE))
    {
        FILE *fp = fopen(USERS_FILE, "w");

        if (fp != NULL)
            fclose(fp);
    }

    if (!file_exists("data/logs/system.log"))
    {
        FILE *fp = fopen("data/logs/system.log", "w");

        if (fp != NULL)
            fclose(fp);
    }

    write_system_log("init_system", "success");
}

// 프로그램 시작하고 메인 메뉴 실행함
int main(void)
{
    Session session;

    memset(&session, 0, sizeof(Session));

    init_system();

    show_main_menu(&session);

    return 0;
}
