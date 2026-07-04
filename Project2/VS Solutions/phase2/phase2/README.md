# README phase2

## <구현 내용>
-- 한 process의 output이 다른 process의 input이 될 수 있도록 pipe을 통한 file descriptor 설정을 통해 여러 command가 복합적인
   작업을 수행할 수 있도록 phase1의 코드를 수정 및 확장

## <주요 구현 방법>
1) Command split
-- strtok()을 이용해 '|'를 기준으로 각 command line 분리 및 cmd_pipe 배열에 순서대로 저장

2) parseline() 수정
-- command line을 한 문자씩 순회하며 "가 나올 경우 다음 "가 나올때까지 공백 포함 하나의 string으로 인식 및 argv에 저장
   " 나오지 않은 general case의 경우 기존 parseline 로직과 동일하게 공백 기준으로 argv에 command 저장 및 의미 없는 space character는 무시

3) 각 command line 실행
-- for loop을 통해 각 cmd_pipe에 저장된 command line을 다시 parseline()으로 분리 및 실행
   이때 |를 통한 multi command가 아닌 cd와 같이 single builtin command가 들어오면 parent에서 builtin command 즉시 실행 및 eval() 종료
   만일 multi command 중 builtin command가 들어온 경우 child process에서 builtin command 실행

4) 각 pipe 연결 및 회수 설계
   (1) parent에서 pipe_fds[2] 선언 및 pipe(pipe_fds)를 통해 kernel에 pipe 생성. 이때 prev_fds는 처음에 STDIN_FILENO로 설정
   (2) fork를 통한 child 생성 및 pipe_fds 값 복제 후, pipe_fds의 입구 close
   (3) dup2(prev_fd, STDIN_FILENO)를 통한 child의 0번 file descriptor를 pipe_fd로 변경 및 child의 prev_fd close
   (4) dup2(pipe_fds[1], STDOUT_FILENO)를 통한 child의 1번 file descriptor를 pipe_fds[1]로 변경 및 미사용 pipe_fds 참조 close
   (5) parent에서 새로운 pipe를 kernel에 생성 후 미사용 pipe_fds close 및 prev_fd를 새로운 pipe_fds[0]로 설정
   (6) for를 통해 생성되는 모든 child에 대해 (2)~(5) 반복
   (7) 마지막 child까지 terminate 후 parent에서 모든 zombie process reap

## <실행 결과>
-- ls -al | grep filename: filename이 포함된 모든 file들의 정보 나열
ex) ls -al | grep myshell
     -rwxr-xr-x 1 cse20221629 under 139368 Apr  9 12:54 myshell
     -rw-r--r-- 1 cse20221629 under   4829 Apr  9 11:01 myshell.c
     -rw-r--r-- 1 cse20221629 under  35720 Apr  9 12:54 myshell.o

-- ls | grep filename: filename이 포함된 모든 file 나열
ex) ls | grep myshell
    myshell
    myshell.c
    myshell.o

-- cat filename | less: filename의 내용 출력 및 방향키와 같은 키로 스크롤 등의 기능 활성화

-- cat filename | grep -i "string" | sort -r: string이 포함된 line들을 알파벳 역순으로 출력
ex) cat myshell.c | grep -i "= NULL" | sort -r
    if (argv[1] != NULL) /* Target directory exists */
                    if (argv[0] == NULL)
                    else if ((target_dir = getenv("HOME")) == NULL) { /* HOME path not set */
            argv[argc] = NULL;
                    argv[--argc] = NULL;

-> myshell.c 중 "= NULL"이 포함된 모든 line들을 알파벳 역순으로 출력하는 것을 확인할 수 있다.