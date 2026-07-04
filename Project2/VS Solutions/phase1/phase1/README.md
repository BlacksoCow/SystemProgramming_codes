# README phase1

## <구현 내용>
-- fork()와 exec() system call을 활용하여 child process을 실행 및 reaping하는 shell 구현

## <주요 구현 방법>
1) Command input
-- User의 command를 fgets를 통해 읽어 parseline을 통해 각 command에 대한 내용 분리 후,
   fork()를 통핸 child process 생성 및 execvp()를 통한 parent로부터 복제된 기존 내용을 argv로 대체

2) Builtin commands 예외
-- 만약 cd, exit과 같이 builtin command가 들어온 경우, fork() 전 builtin_command()를 통해 따로 예외처리
   각 builtin command에 맞는 동작 실행 및 return 1을 통한 parent의 fork() 방지

   - cd: chdir() syscall을 통한 현재 directory에서 chdir의 argument directory로 변경
   이때 argument가 NULL일 경우, getenv()를 통해 home directory로 change directory 실행
   - exit: 현재 실행 중인 모든 child process terminate 및 현재 process terminate
   - &: return 1을 통해 builtin_command임을 표시 이후 무시

3) Parent의 child reaping
-- Builtin command가 아닌 경우 Parent process는 child process가 terminate될 때까지 waitpid()를 통해 block 후,
   child가 exit됐을 때 zombie process 방지를 위한 reaping 시행

## <실행 결과>
-- ls, mkdir, rmdir, touch, cat, echo와 같은 non-builtin command는 child process가 실행 및
   cd, exit과 같은 builtin command는 parent process에서 즉시 처리

ex) ls
    csapp.c  csapp.h  csapp.o  Makefile  myshell  myshell.c  myshell.h  myshell.o  README.md

ex) mkdir testdir (이후 ls)
    csapp.c  csapp.h  csapp.o  Makefile  myshell  myshell.c  myshell.h  myshell.o  README.md  testdir

ex) rmdir testdir (이후 ls)
    csapp.c  csapp.h  csapp.o  Makefile  myshell  myshell.c  myshell.h  myshell.o  README.md

ex) cat myshell.h

    #ifndef __MYSHELL_H__
    #define __MYSHELL_H__

    #define MAXARGS 128

    /* Function prototypes */
    void eval(char* cmdline);
    int builtin_command(char** argv);
    int parseline(char* buf, char** argv);

    #endif

ex) echo test string
    test string

ex) cd testdir (이후 pwd)
    /sogang/under/cse20221629/SystemProgramming/Project2/phase1/testdir

ex) cd (이후 pwd)
    /sogang/under/cse20221629

ex) exit: 즉시 종료