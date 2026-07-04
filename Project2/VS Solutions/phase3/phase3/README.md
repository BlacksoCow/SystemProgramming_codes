# README phase3

## <구현 내용>
-- Process가 background에서 돌아갈 수 있도록 phase1, phase2와 달리 job이라는 개념을 도입하고, job list에 현재 command 전체에 대한
    job을 추가, 삭제, 및 status 변경을 통해 background와 foreground를 자유롭게 오갈 수 있도록 확장
   이때 각 signal들을 정교하게 관리하기 위해 Sigprocmask 및 Signal, SignalHandler 등 signal 처리가 용이할 수 있도록 구조 확장

## <주요 구현 방법>
(1) job 구조체 및 관련 함수 생성
-- command line으로 받은 job을 foreground 및 background로 status를 설정하고 해당 process들을 하나의 process group으로 묵기 위해
   job structure를 설계 및 해당 job을 job list에 추가, 삭제, 탐색하기 위한 함수 추가 구현

(2) 각 chlid process와 parent process의 process group 분리
-- Child process는 parent process와 다른 pgid를 가지게 하기 위해 setpgid로 process group을 분리하고 마지막 child까지 생성이 완료된 경우
   첫번째 child를 process group의 리더로 보고 addjob을 통해 job list에 해당 job 추가

(3) foreground와 background의 parent 역할 분리
-- Foreground process의 경우 tcsetpgrp를 통해 child에게 terminal 제어권을 넘기고, parent를 foreground에서 running 중인 child만 reap
   이때 foreground job이 완료될 때까지 parent를 Sigsuspend를 통해 suspend한 뒤 작업 완료시 다시 terminal 제어권을 parent에게 복구
   Background process의 경우 parent가 child를 기다리지 않고 현재 job에 대한 정보한 출력한 뒤 다시 parent 실행 후 Sigchld와 같은 signal에
   의해 job들의 status 설정 및 job 삭제

(4) jobs / bg / fg / kill builtin command 추가
-- jobs: 현재 돌아가고 있는 job들을 확인하기 위해 job list 출력 및 status 표시
   bg: 현재 background에서 stopped된 job들을 다시 background에서 running status로 변경
   fg: 현재 background에서 stopped 또는 running status인 job들을 foreground로 가져와서 run
   kill: Process를 즉시 종료 및 terminated status로 변경

(5) Signal handler 구현
-- sigchld_handler: SIGCHLD에 대한 handler로 waitpid에서 WNOHANG | WUNTRACED option을 통해 현재까지 terminated 또는 stopped된
   process를 감지하여 어떤 signal을 받았는지를 바탕으로 해당 jobs의 status 설정
-- sigint_handler: ctrl + c를 통해 SIGINT가 발생했을 때 현재 running 중인 foreground job 탐색 후, 없으면 즉시 입력 프롬프트 출력
-- sigtstp_handler: ctrl + z를 통해 SIGTSTP가 발생했을 때 현재 running 중인 foreground job 탐색 후, 없으면 즉시 입력 프롬프트 출력

## <실행 결과>
-- ls -al | grep my &: Background에서 "ls -al | grep my" command 실행
ex) ls -al | grep my &
   [1] 426392
   CSE4100-SP-P2> -rwxr-xr-x 1 cse20221629 under 174184 Apr 12 08:33 myshell
   -rw-r--r-- 1 cse20221629 under  15185 Apr 12 08:33 myshell.c
   -rw-r--r-- 1 cse20221629 under   1293 Apr 12 08:33 myshell.h
   -rw-r--r-- 1 cse20221629 under  88800 Apr 12 08:33 myshell.o
   CSE4100-SP-P2>

-- cat myshell.c | grep -i "sigset_t " | sort -r &: Background에서 myshell.c 중 "sigset_t "가 들어간 부부을 뒤 알파벳 역순으로 출력
ex) cat myshell.c | grep -i "sigset_t " | sort -r &
   [2] 429078
   CSE4100-SP-P2>          sigset_t mask_all, prev_one, empty_mask;
           sigset_t mask_all, prev_one;
           sigset_t mask_all, mask_one, prev_one; /* Signal sets */
                   sigset_t empty_set;
   CSE4100-SP-P2>

-- sleep 10m &: Background에서 sleep 10m 실행
ex) sleep 10m &
   [3] 430179
   CSE4100-SP-P2>

-- jobs: 현재 job들의 정보 모두 출력
ex) jobs
   [1] Done            ls -al | grep my &
   [2] Done            cat myshell.c | grep -i "sigset_t " | sort -r &
   [3] Running         sleep 10m &
   CSE4100-SP-P2>

-- fg: 입력한 job_id에 해당하는 job 또는 미입력 시 default로 설정된 job을 foreground로 이동
ex) fg %3 후 ctrl + z
   sleep 10m &
   ^Z
   [3]+ Stopped                    sleep 10m &
   CSE4100-SP-P2>

-- bg: 입력한 job_id에 해당하는 job 또는 미입력 시 default로 설정된 job이 background에서 stopped이면 다시 running 상태로 변경
ex) bg 후 jobs
   [3]+ sleep 10m &
   CSE4100-SP-P2> jobs
   [3] Running         sleep 10m &
   CSE4100-SP-P2>

-- kill: 입력한 job_id에 해당하는 job 즉시 terminate
ex) kill %3 후 jobs
   CSE4100-SP-P2> kill %3
   CSE4100-SP-P2> jobs
   [3] Terminated      sleep 10m &
   CSE4100-SP-P2>