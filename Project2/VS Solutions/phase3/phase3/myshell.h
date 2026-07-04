#ifndef __MYSHELL_H__
#define __MYSHELL_H__

#define MAXARGS 128
#define MAXJOBS 32

/* Job structure */
struct job {
	pid_t job_pgid;			/* Job pgid */
	pid_t last_pid;			/* Last process id */
	int job_id;				/* Job id */
	int status;				/* Job current state */
	char command[MAXLINE];	/* Job command line */
};

/* Job state macro */
#define UNDEFINED	0
#define FOREGROUND	1
#define BACKGROUND	2
#define STOPPED		3
#define DONE		4
#define TERMINATED	5
#define EXIT127		6

/* Function prototypes */
void eval(char* cmdline);
int builtin_command(char** argv);
int parseline(char* buf, char** argv);

int addjob(struct job* jobs, pid_t job_pgid, pid_t last_pid, int job_id, int status, char* command);
int deletejob_by_job_pgid(struct job* jobs, pid_t job_pgid);
int deletejob_by_job_id(struct job* jobs, int job_id);
void listjob(struct job* jobs);
struct job* getjob_default(struct job* jobs);
struct job* getjob_by_job_pgid(struct job* jobs, pid_t job_pgid);
struct job* getjob_by_last_pid(struct job* jobs, pid_t last_pid);
struct job* getjob_by_job_id(struct job* jobs, int job_id);
struct job* getjob_fg(struct job* jobs);

/* Signal handlers */
void sigchld_handler(int sig);
void sigint_handler(int sig);
void sigtstp_handler(int sig);

#endif