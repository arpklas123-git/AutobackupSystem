# AutoBackupSystem 프로젝트 구현 지시서

## 1. 프로젝트 개요

이 프로젝트는 C 언어 기반의 자동 백업 시스템이다. Ubuntu/Linux 환경을 우선 대상으로 구현하되, 추후 windows에서도 동작할 수 있도록 크로스플랫폼 구조를 고려한다.

사용자는 회원가입 및 로그인을 통해 자신의 백업 대상 디렉토리를 등록하고, 시스템은 해당 디렉토리의 파일을 백업할 수 있어야 한다. 현재 단계에서는 회원 관리, 세션 관리, 로그 시스템, 사용자별 폴더 생성까지 구현되어 있으며, 이후 실제 백업 기능을 단계적으로 추가한다.

---

## 2. 현재 구현 완료된 기능

### 2.1 시스템 초기화
- `data/` 폴더 생성
- `data/backup/` 폴더 생성
- `data/logs/` 폴더 생성
- `data/users.txt` 파일 생성
- `data/logs/system.log` 파일 생성

### 2.2 회원 관리
- 회원가입
- 로그인
- 로그아웃
- 비밀번호 변경
- 백업 대상 경로 변경
- 회원 탈퇴

### 2.3 세션 관리
- 로그인 여부 저장
- 현재 로그인 사용자 정보 저장

### 2.4 로그 시스템
- 시스템 로그 기록
- 사용자별 로그 기록
- 작업 시간, 사용자 ID, 작업 종류, 결과 기록

### 2.5 사용자별 데이터 구조
- 회원가입 시 `data/backup/user_id/` 폴더 생성
- 회원가입 시 `data/logs/user_id.log` 파일 생성

---

## 3. 아직 구현되지 않은 기능

### 3.1 백업 기능
- 파일 복사
- 백업 대상 디렉토리 스캔
- 타임스탬프 기반 백업 폴더 생성
- 즉시 백업 기능
- 변경된 파일만 백업하는 증분 백업

### 3.2 자동 감시 기능
- 주기적 디렉토리 검사
- 파일 수정 시간 비교
- 파일 크기 비교
- 변경 파일 감지
- 일정 시간 대기 후 반복 검사

### 3.3 복구 기능
- 백업 목록 조회
- 사용자가 복구할 백업 선택
- 기존 파일 존재 시 덮어쓰기 확인
- 선택한 백업 파일 복구

### 3.4 백업 삭제 기능
- 백업 목록 조회
- 사용자가 삭제할 백업 선택
- 삭제 전 확인 메시지 출력
- 선택한 백업 폴더 삭제

### 3.5 회원 탈퇴 보완
현재 회원 탈퇴는 `users.txt`에서 회원 정보를 삭제하는 수준이다. 추후 다음 기능까지 포함해야 한다.
- `data/backup/user_id/` 폴더 삭제
- `data/logs/user_id.log` 파일 삭제

---

## 4. 최종 프로그램 흐름

```text
프로그램 시작
 → 시스템 초기화
 → 메인 메뉴
    → 회원가입
    → 로그인
        → 사용자 메뉴
            → 자동 감시 시작
            → 즉시 백업
            → 백업 목록 조회
            → 백업 복구
            → 백업 삭제
            → 비밀번호 변경
            → 백업 경로 변경
            → 회원 탈퇴
            → 로그아웃
 → 프로그램 종료
```

---

## 5. 자동 백업 알고리즘

```text
알고리즘 : 증분 백업

입력  : 백업 대상 디렉토리
출력 : 백업 파일 및 로그 기록

1. 백업 대상 디렉토리를 스캔한다.
2. 디렉토리 내 모든 파일에 대해 반복한다.
3.     파일 경로를 확인한다.
4.     수정 시간을 확인한다.
5.     파일 크기를 확인한다.
6.     이전 상태와 비교한다.
7.     만약 새 파일이거나 수정된 파일이면
8.         타임스탬프 기반 백업 폴더를 생성한다.
9.         해당 파일을 백업 폴더에 복사한다.
10.        로그를 기록한다.
11.    그렇지 않으면
12.        해당 파일을 건너뛴다.
13. 현재 상태를 저장한다.
14. 일정 시간 대기한다.
15. 위 과정을 반복한다.
```

---

## 6. 추천 프로젝트 파일 구조

```text
AutoBackupSystem_Project/
├── src/
│   ├── main.c
│   ├── menu.c
│   ├── user.c
│   ├── log.c
│   ├── backup.c
│   ├── monitor.c
│   ├── restore.c
│   ├── delete.c
│   ├── platform_windows.c
│   └── platform_linux.c
│
├── include/
│   ├── config.h
│   ├── menu.h
│   ├── user.h
│   ├── log.h
│   ├── backup.h
│   ├── monitor.h
│   ├── restore.h
│   ├── delete.h
│   └── platform.h
│
├── data/
│   ├── users.txt
│   ├── backup/
│   └── logs/
│
└── README.md
```

---

## 7. 현재 핵심 구조체

### 7.1 User

```c
typedef struct {
    char id[MAX_ID_LEN];
    char password[MAX_PW_LEN];
    char backup_path[MAX_PATH_LEN];
} User;
```

### 7.2 Session

```c
typedef struct {
    int is_logged_in;
    User current_user;
} Session;
```

### 7.3 추후 추가 예정 구조체 예시

```c
typedef struct {
    char file_path[MAX_PATH_LEN];
    long file_size;
    long modified_time;
} FileInfo;
```

```c
typedef struct {
    char user_id[MAX_ID_LEN];
    char backup_name[100];
    char backup_path[MAX_PATH_LEN];
    char created_at[30];
} BackupInfo;
```

---

## 8. 현재 주요 헤더 상수

`include/config.h` 기준으로 다음 상수를 사용한다.

```c
#define MAX_ID_LEN 50
#define MAX_PW_LEN 100
#define MAX_PATH_LEN 260
#define MAX_LINE_LEN 512

#define USERS_FILE "data/users.txt"
#define BACKUP_ROOT "data/backup"
#define LOG_ROOT    "data/logs"
```

---

## 9. 코딩 스타일 요구사항

### 9.1 주석
- 모든 함수에는 함수 설명 주석을 작성한다.
- 중요한 처리 흐름마다 상세 주석을 작성한다.
- 초보자가 읽어도 이해할 수 있을 정도로 설명한다.
- 특히 파일 처리, 포인터, 구조체, 경로 처리 부분은 자세히 설명한다.

### 9.2 모듈 분리
- 회원 기능은 `user.c`
- 메뉴 기능은 `menu.c`
- 로그 기능은 `log.c`
- 백업 기능은 `backup.c`
- 자동 감시 기능은 `monitor.c`
- 복구 기능은 `restore.c`
- 삭제 기능은 `delete.c`
- 운영체제별 처리는 `platform_windows.c`, `platform_linux.c`

### 9.3 안전성
- 파일 열기 실패 여부를 반드시 확인한다.
- 사용자 입력이 비어 있는지 확인한다.
- 삭제 전에는 반드시 확인 메시지를 출력한다.
- 오류 발생 시 프로그램이 강제 종료되지 않도록 한다.
- 오류는 가능한 로그로 기록한다.

### 9.4 구현 수준
- 대학교 2학년 C 프로그래밍 프로젝트 수준으로 구현한다.
- 너무 복잡한 고급 기능보다 구조가 명확하고 설명 가능한 코드를 우선한다.
- Windows에서 먼저 동작하도록 구현한다.
- 추후 Linux 확장이 가능하도록 platform 모듈 구조를 유지한다.

---

## 10. 컴파일 명령어

Windows + GCC 기준:

```bash
gcc src/main.c src/menu.c src/user.c src/log.c src/platform_windows.c -Iinclude -o autobackup.exe
```

백업 기능 추가 후:

```bash
gcc src/main.c src/menu.c src/user.c src/log.c src/backup.c src/monitor.c src/restore.c src/delete.c src/platform_windows.c -Iinclude -o autobackup.exe
```

실행:

```bash
.\autobackup.exe
```

---

## 11. 다음 구현 순서

1. `backup.h`, `backup.c` 작성
2. 파일 복사 함수 구현
3. 타임스탬프 백업 폴더 생성 함수 구현
4. 즉시 백업 함수 구현
5. 사용자 메뉴에 `Backup Now` 연결
6. 디렉토리 스캔 구현
7. 자동 감시 구현
8. 복구 기능 구현
9. 백업 삭제 기능 구현
10. 회원 탈퇴 시 백업 폴더/로그 파일 삭제 보완

---

## 12. Codex에게 우선 요청할 작업

다음 작업부터 이어서 구현한다.

### 우선 구현할 작업
`backup.h`와 `backup.c`를 작성한다.

구현해야 할 함수 예시:

```c
int copy_file(const char *src_path, const char *dest_path);
void make_timestamp(char *buffer, int size);
int create_timestamp_backup_folder(const char *user_id, char *backup_folder_path, int size);
int backup_now(Session *session);
```

### 요구사항
- LINUX/Ubuntu 환경에서 동작해야 한다.
- `platform.h`의 함수를 최대한 활용한다.
- 로그 기록은 `write_user_log()`, `write_system_log()`를 사용한다.
- 코드에는 상세한 한글 주석을 작성한다.
- 기존 파일 구조와 함수명을 최대한 유지한다.
- 초보자도 이해할 수 있도록 복잡한 코드는 피한다.

---

## 13. 주의할 점

- 헤더 파일명 오타 주의
  - `config.h`
  - `menu.h`
  - `user.h`
  - `platform.h`
  - `log.h`
- 예전에 `cogfig.h`, `manu.h`처럼 오타가 발생한 적이 있으므로 파일명 확인 필수
- 컴파일 에러 발생 시 먼저 파일 위치와 include 경로를 확인한다.
- `-Iinclude` 옵션을 빼먹지 않는다.
- 백업 경로에 공백이 포함될 수 있으므로 `fgets()` 기반 입력을 유지한다.
- Windows 경로 구분자 문제를 고려하되, 내부 저장 경로는 `/` 기반으로 우선 처리한다.

---

## 14. 현재 프로젝트 목표 한 줄 요약

사용자 인증 기반으로 파일 변경을 감지하여 자동 백업, 즉시 백업, 복구, 백업 삭제, 회원 탈퇴 기능을 제공하는 C 기반 자동 백업 시스템을 구현한다.
