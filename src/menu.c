#include <stdio.h>
#include "menu.h"
#include "user.h"
#include "backup.h"

// 메뉴 번호 입력받음
static int input_menu_number(void)
{
    int choice;

    printf("Select: ");
    scanf("%d", &choice);
    getchar();

    return choice;
}

// 로그인 사용자 메뉴 출력하고 선택 기능 실행함
void show_user_menu(Session *session)
{
    int choice;

    while (session->is_logged_in)
    {
        printf("\n====================================\n");
        printf(" Welcome, %s\n", session->current_user.id);
        printf("====================================\n");
        printf("1. Backup Now\n");
        printf("2. Backup List\n");
        printf("3. Restore Backup\n");
        printf("4. Delete Backup\n");
        printf("5. Change Password\n");
        printf("6. Change Backup Directory\n");
        printf("7. Delete Account\n");
        printf("8. Logout\n");
        printf("Select: ");

        scanf("%d", &choice);
        getchar();

        switch (choice)
        {
            case 1:
                backup_now(session);
                break;

            case 2:
                list_backups(session);
                break;

            case 3:
                restore_backup(session);
                break;

            case 4:
                delete_backup(session);
                break;

            case 5:
                change_password(session);
                break;

            case 6:
                change_backup_path(session);
                break;

            case 7:
                delete_account(session);
                break;

            case 8:
                logout(session);
                break;

            default:
                printf("Invalid input.\n");
        }
    }
}

// 메인 메뉴 출력하고 로그인 또는 회원가입 처리함
void show_main_menu(Session *session)
{
    int choice;

    while (1)
    {
        printf("\n====================================\n");
        printf("       AUTO BACKUP SYSTEM\n");
        printf("====================================\n");
        printf("1. Login\n");
        printf("2. Sign Up\n");
        printf("3. Exit\n");

        choice = input_menu_number();

        switch (choice)
        {
            case 1:
                if (login(session))
                    show_user_menu(session);
                break;

            case 2:
                sign_up();
                break;

            case 3:
                printf("Exit the program.\n");
                return;

            default:
                printf("Invalid input.\n");
        }
    }
}
