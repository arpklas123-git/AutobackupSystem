#ifndef USER_H
#define USER_H

#include "config.h"

// 회원가입 처리함
int sign_up(void);

// 로그인 처리함
int login(Session *session);

// 로그아웃 처리함
void logout(Session *session);

// 회원 탈퇴 처리함
int delete_account(Session *session);

// 현재 사용자 비밀번호 변경함
int change_password(Session *session);

// 현재 사용자 백업 대상 경로 변경함
int change_backup_path(Session *session);

#endif
