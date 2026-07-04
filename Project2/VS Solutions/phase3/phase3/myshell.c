/* $begin shellmain */
#include "csapp.h"
#include "myshell.h"

/* Current job list */
static struct job jobs[MAXJOBS];

/* Next job id */
static int next_job_id = 1;

/* Each process group id */
static pid_t job_pgid = 0;

int main(int argc, char** argv) {
	/* Command line */
	char cmdline[MAXLINE];

	/* Install signal handlers */
	Signal(SIGCHLD, sigchld_handler);
	Signal(SIGINT, sigint_handler);
	Signal(SIGTSTP, sigtstp_handler);

	/* Ignore signal when changing terminal owner */
	Signal(SIGTTOU, SIG_IGN);
	Signal(SIGTTIN, SIG_IGN);

	while (1) {
		/* Read */
		printf("CSE4100-SP-P2> ");
		fgets(cmdline, MAXLINE, stdin);
		if (feof(stdin)) exit(0);

		/* Evaluate */
		eval(cmdline);
	}
}
/* $end shellmain */

/* $begin eval */
/* eval - Evaluate a command line */
void eval(char* cmdline) {
	int pipe_argc = 0;          /* Number of commands */
	char* cmd_pipe[MAXARGS];    /* Holds tokenized command line */

	char command[MAXLINE];		/* Copy of command line */
	char* argv[MAXARGS];        /* Argument list execvp() */
	char buf[MAXLINE];          /* Holds modified command line */
	int bg;                     /* Should the job run in bg or fg? */
	pid_t pid;                  /* Process id */
	
	int pipe_fds[2];            /* Holds file descriptor number in kernel */
	int prev_fd = STDIN_FILENO; /* Previous file desctriptor */

	sigset_t mask_all, mask_one, prev_one; /* Signal sets */

	/* Initialize signal sets */
	Sigfillset(&mask_all);
	Sigemptyset(&mask_one);
	Sigaddset(&mask_one, SIGCHLD);

	/* Tokenize command line by pipe and execute */
	strcpy(command, cmdline);
	char* ptr = strtok(command, "|");
	while (ptr) {
		cmd_pipe[pipe_argc++] = ptr;
		ptr = strtok(NULL, "|");
	}

	/* Determine whether command line is background process */
	char temp_buf[MAXLINE];
	char* temp_argv[MAXARGS];
	strcpy(temp_buf, cmd_pipe[pipe_argc - 1]);
	int is_bg = parseline(temp_buf, temp_argv);

	/* Execute for every tokenized command */
	Sigprocmask(SIG_BLOCK, &mask_one, &prev_one);
	for (int i = 0; i < pipe_argc; i++) {
		/* Parse command and ignore empty command */
		strcpy(buf, cmd_pipe[i]);
		bg = parseline(buf, argv);
		if (argv[0] == NULL) {
			Sigprocmask(SIG_SETMASK, &prev_one, NULL);
			return;
		}

		/* Execute single builtin command and immediately return */
		if (pipe_argc == 1 && builtin_command(argv)) {
			Sigprocmask(SIG_SETMASK, &prev_one, NULL);
			return;
		}

		/* Pipe in kernel when next command exists */
		if (i < pipe_argc - 1) {
			if (pipe(pipe_fds) < 0) {
				fprintf(stderr, "Pipe error: %s", strerror(errno));
				exit(0);
			}
		}

		/* Child process */
		if ((pid = Fork()) == 0) {
			/* Unblock SIGCHLD in child process and set pgid */
			Sigprocmask(SIG_SETMASK, &prev_one, NULL);
			Setpgid(0, (i == 0 ? 0 : job_pgid));
			if(!is_bg) tcsetpgrp(STDIN_FILENO, (i == 0 ? getpid() : job_pgid));

			/* Connect child pipe input to previous output and close unused pipe */
			if (prev_fd != STDIN_FILENO) {
				dup2(prev_fd, STDIN_FILENO);
				close(prev_fd);
			}

			/* Connect child output to pipe and close unused pipe */
			if (i < pipe_argc - 1) {
				dup2(pipe_fds[1], STDOUT_FILENO);
				close(pipe_fds[0]);
				close(pipe_fds[1]);
			}

			/* Execute builtin command and exit child immediately */
			if (builtin_command(argv))
				exit(0);

			/* Otherwise execute child process */
			Signal(SIGCHLD, SIG_DFL);
			Signal(SIGINT, SIG_DFL);
			Signal(SIGTSTP, SIG_DFL);
			Signal(SIGTTIN, SIG_DFL);
			Signal(SIGTTOU, SIG_DFL);
			if (execvp(argv[0], argv) < 0) {
				printf("%s: Command not found.\n", argv[0]);
				exit(127);
			}
		}

		/* Parent process */
		/* Close prev_fd and restore new one */
		if (prev_fd != STDIN_FILENO)
			close(prev_fd);
		if (i < pipe_argc - 1) {
			close(pipe_fds[1]);
			prev_fd = pipe_fds[0];
		}

		/* Set child pgid from parent */
		if (i == 0)
			job_pgid = pid;
		setpgid(pid, job_pgid);
	}
	if (addjob(jobs, job_pgid, pid, next_job_id, (is_bg ? BACKGROUND : FOREGROUND), cmdline))
		next_job_id++;
	Sigprocmask(SIG_SETMASK, &prev_one, NULL);

	/* Close last previous file descriptor */
	if (prev_fd != STDIN_FILENO)
		close(prev_fd);

	/* Suspend parent until foreground job is deleted */
	if (!is_bg) {
		tcsetpgrp(STDIN_FILENO, job_pgid);
		sigset_t empty_set;
		Sigemptyset(&empty_set);
		while (getjob_fg(jobs) != NULL)
			Sigsuspend(&empty_set);
		tcsetpgrp(STDIN_FILENO, getpgrp());
	}
	/* Parent continues without waiting for background job */
	else {
		struct job* cur_job = getjob_by_job_pgid(jobs, job_pgid);
		if(cur_job != NULL)
			printf("[%d] %d\n", cur_job->job_id, cur_job->job_pgid);
	}
	return;
}

/* If first arg is a builtin command, run it and return true */
int builtin_command(char** argv) {
	/* cd command */
	if (!strcmp(argv[0], "cd")) {
		char* target_dir;
		if (argv[1] != NULL) /* Target directory exists */
			target_dir = argv[1];
		else if ((target_dir = getenv("HOME")) == NULL) { /* HOME path not set */
			fprintf(stderr, "cd: HOME not set\n");
			return 1;
		}
		if (chdir(target_dir) < 0)
			printf("cd %s: No such file or directory\n", target_dir);
		return 1;
	}

	/* exit command */
	if (!strcmp(argv[0], "exit"))
		exit(0);

	/* Ignore singleton & */
	if (!strcmp(argv[0], "&"))
		return 1;

	/* jobs command */
	if (!strcmp(argv[0], "jobs")) {
		listjob(jobs);
		return 1;
	}

	/* bg or fg command */
	if (!strcmp(argv[0], "bg") || !strcmp(argv[0], "fg")) {
		/* Search target_job based on command arguments */
		int target_job_id;
		struct job* target_job = NULL;
		if (argv[1] == NULL) {
			target_job = getjob_default(jobs);
			if (target_job == NULL) {
				printf("-bash: %s: current: no such job\n", argv[0]);
				return 1;
			}
			target_job_id = target_job->job_id;
		}
		else {
			target_job_id = (argv[1][0] == '%') ? atoi(&argv[1][1]) : atoi(argv[1]);
			target_job = getjob_by_job_id(jobs, target_job_id);
		}

		/* No such job found */
		if (target_job == NULL) {
			printf("-bash: %s: %d: no such job\n", argv[0], target_job_id);
			return 1;
		}

		/* Signal target_job to continue */
		Kill(-(target_job->job_pgid), SIGCONT);

		sigset_t mask_all, prev_one, empty_mask;
		Sigfillset(&mask_all);
		Sigemptyset(&empty_mask);

		Sigprocmask(SIG_BLOCK, &mask_all, &prev_one);
		/* bg command */
		if (!strcmp(argv[0], "bg")) {
			/* Target job is already running in background */
			if (target_job->status == BACKGROUND) {
				printf("-bash: bg: job%d already in background\n", target_job->job_id);
				Sigprocmask(SIG_SETMASK, &prev_one, NULL);
				return 1;
			}
			printf("\n[%d]+ %s", target_job->job_id, target_job->command);
			target_job->status = BACKGROUND;
			
		}
		/* fg command */
		else if (!strcmp(argv[0], "fg")) {
			target_job->status = FOREGROUND;
			printf("%s", target_job->command);
			tcsetpgrp(STDIN_FILENO, target_job->job_pgid);
			while (getjob_fg(jobs))
				Sigsuspend(&empty_mask);
			tcsetpgrp(STDIN_FILENO, getpgrp());
		}
		Sigprocmask(SIG_SETMASK, &prev_one, NULL);
		return 1;
	}

	/* kill command */
	if (!strcmp(argv[0], "kill")) {
		if (argv[1] == NULL || argv[1][0] != '%') {
			printf("kill: usage: kill %%[job_id]\n");
			return 1;
		}
		/* Search target_job based on command arguments */
		struct job* target_job = getjob_by_job_id(jobs, atoi(&argv[1][1]));
		/* Terminate target_job */
		if (target_job != NULL) {
			Kill(-(target_job->job_pgid), SIGTERM);
			if (target_job->status == STOPPED)
				Kill(-(target_job->job_pgid), SIGCONT);
		}
		else
			printf("-bash: kill: %d: no such job\n", atoi(&argv[1][1]));
		return 1;
	}

	return 0; /* Not a builtin command */
}
/* $end eval */

/* $begin parseline */
/* parseline - Parse the command line and build the argv array */
int parseline(char* buf, char** argv) {
	char* delim;         /* Points to first space delimiter */
	int argc;            /* Number of args */
	int bg;              /* Background job? */

	buf[strlen(buf) - 1] = ' ';   /* Replace trailing '\n' with space */
	while (*buf && (*buf == ' ')) /* Ignore leading spaces */
		buf++;

	/* Build the argv list */
	argc = 0;
	while (*buf) {
		if (*buf == '"') { /* If "" string exists */
			argv[argc++] = ++buf; /* Store starting position and move until string ends */
			while (*buf && *buf != '"')
				buf++;
		}
		else { /* General case: Move until next blank */
			argv[argc++] = buf;
			while (*buf && *buf != ' ')
				buf++;
		}
		if (*buf) { /* Replace end with NULL character and move on */
			*buf = '\0';
			buf++;
		}
		while (*buf && (*buf == ' ')) /* Ignore spaces */
			buf++;
	}
	argv[argc] = NULL;

	if (argc == 0) /* Ignore blank line */
		return 1;

	/* Should the job run in the background? */
	if ((bg = (*argv[argc - 1] == '&')) != 0)
		argv[--argc] = NULL;

	return bg;
}
/* $end parseline */

/* $begin addjob */
/* addjob - Add current job to jobs list */
int addjob(struct job* jobs, pid_t job_pgid, pid_t last_pid, int job_id, int status, char* command) {
	if (job_pgid <= 0) return 0;
	for (int i = 0; i < MAXJOBS; i++) {
		if (jobs[i].job_pgid != 0) continue;
		jobs[i].job_pgid = job_pgid;
		jobs[i].last_pid = last_pid;
		jobs[i].job_id = job_id;
		jobs[i].status = status;
		strcpy(jobs[i].command, command);
		return 1;
	}
	fprintf(stderr, "Too many jobs\n");
	return 0;
}
/* $end addjob */

/* $begin deletejob_by_job_pgid */
/* deletejob_by_job_pgid - Delete job corresponding to JOB_PGID from jobs list */
int deletejob_by_job_pgid(struct job* jobs, pid_t job_pgid) {
	if (job_pgid <= 0) return 0;
	for (int i = 0; i < MAXJOBS; i++) {
		if (jobs[i].job_pgid != job_pgid) continue;
		jobs[i].job_pgid = 0;
		jobs[i].job_id = 0;
		jobs[i].status = UNDEFINED;
		memset(jobs[i].command, '\0', MAXLINE);
		return 1;
	}
	fprintf(stderr, "Current job_pgid is not in job list\n");
	return 0;
}
/* $end deletejob_by_job_pgid */

/* $begin deletejob_by_job_id */
/* deletejob_by_job_id - Delete job corresponding to JOB_ID from jobs list */
int deletejob_by_job_id(struct job* jobs, int job_id) {
	if (job_id <= 0) return 0;
	for (int i = 0; i < MAXJOBS; i++) {
		if (jobs[i].job_id != job_id) continue;
		jobs[i].job_pgid = 0;
		jobs[i].job_id = 0;
		jobs[i].status = UNDEFINED;
		memset(jobs[i].command, '\0', MAXLINE);
		return 1;
	}
	fprintf(stderr, "Current job_id is not in job list\n");
	return 0;
}
/* $end deletejob_by_job_id */

/* $begin listjob */
/* listjob - List the running and stopped background jobs */
void listjob(struct job* jobs) {
	for (int i = 0; i < MAXJOBS; i++) {
		if (jobs[i].job_pgid == 0) continue;
		const char* status;
		switch (jobs[i].status) {
			case FOREGROUND:
			case BACKGROUND:
				status = "Running";
				break;
			case STOPPED:
				status = "Stopped";
				break;
			case DONE:
				status = "Done";
				break;
			case TERMINATED:
				status = "Terminated";
				break;
			case EXIT127:
				status = "Exit 127";
				break;
			default:
				status = "Undefined";
				break;
		}
		printf("[%d] %-15s %s", jobs[i].job_id, status, jobs[i].command);

		/* Delete job after listing completed or terminated job */
		int job_status = jobs[i].status;
		if (job_status == DONE || job_status == TERMINATED || job_status == EXIT127)
			deletejob_by_job_pgid(jobs, jobs[i].job_pgid);
	}
	return;
}
/* $end listjob */

/* $begin getjob_default */
/* getjob_default - Return the default job when "jobs" argument is empty */
struct job* getjob_default(struct job* jobs) {
	struct job* target_job = NULL;
	/* Find most recent stopped job */
	for (int i = 0; i < MAXJOBS; i++) {
		if (jobs[i].job_pgid != 0 && jobs[i].status == STOPPED) {
			if (target_job == NULL || jobs[i].job_id > target_job->job_id)
				target_job = &jobs[i];
		}
	}

	/* Otherwise find most recent running job in background */
	if (target_job == NULL) {
		for (int i = 0; i < MAXJOBS; i++) {
			if (jobs[i].job_pgid != 0 && jobs[i].status == BACKGROUND) {
				if (target_job == NULL || jobs[i].job_id > target_job->job_id)
					target_job = &jobs[i];
			}
		}
	}
	return target_job;
}
/* $end getjob_default */

/* $begin getjob_by_job_pgid */
/* getjob_by_job_pgid - Search and return job corresponding to JOB_PGID */
struct job* getjob_by_job_pgid(struct job* jobs, pid_t job_pgid) {
	if (job_pgid <= 0) return NULL;
	for (int i = 0; i < MAXJOBS; i++) {
		if (jobs[i].job_pgid == job_pgid)
			return &jobs[i];
	}
	return NULL;
}
/* $end getjob_by_job_pgid */

/* $begin getjob_by_last_pid */
/* getjob_by_last_pid - Search and return job corresponding to LAST_PID */
struct job* getjob_by_last_pid(struct job* jobs, pid_t last_pid) {
	if (last_pid <= 0) return NULL;
	for (int i = 0; i < MAXJOBS; i++) {
		if (jobs[i].last_pid == last_pid)
			return &jobs[i];
	}
	return NULL;
}
/* $end getjob_by_last_pid */

/* $begin getjob_by_job_id */
/* getjob_by_pid - Search and return job corresponding to JOB_ID */
struct job* getjob_by_job_id(struct job* jobs, int job_id) {
	if (job_id <= 0) return NULL;
	for (int i = 0; i < MAXJOBS; i++) {
		if (jobs[i].job_id == job_id)
			return &jobs[i];
	}
	return NULL;
}
/* $end getjob_by_job_id */

/* $begin getjob_fg */
/* getfgjob - Search and return foreground job */
struct job* getjob_fg(struct job* jobs) {
	for (int i = 0; i < MAXJOBS; i++) {
		if (jobs[i].job_pgid > 0 && jobs[i].status == FOREGROUND)
			return &jobs[i];
	}
	return NULL;
}
/* $end getjob_fg */

/* $begin sigchld_handler */
/* sigchld_handler - Signal handler for SIGCHLD */
void sigchld_handler(int sig) {
	int olderrno = errno;
	int status;
	pid_t pid;

	/* Temporary signal sets */
	sigset_t mask_all, prev_one;
	Sigfillset(&mask_all);

	/* Reap only terminated process without waiting all */
	while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0) {
		Sigprocmask(SIG_BLOCK, &mask_all, &prev_one);
		/* Update job status with how last process ended */
		struct job* cur_job = getjob_by_last_pid(jobs, pid);
		if (cur_job != NULL) {
			if (WIFSTOPPED(status)) { /* ctrl + z */
				cur_job->status = STOPPED;
				printf("\n[%d]+ Stopped\t\t\t%s", cur_job->job_id, cur_job->command);
			}
			else { /* Exit or Terminate */
				if (cur_job->status == FOREGROUND) /* Foreground job */
					deletejob_by_job_pgid(jobs, cur_job->job_pgid);
				else { /* Background job */
					if (WIFEXITED(status)) { /* Normal exit */
						if (WEXITSTATUS(status) == 0)
							cur_job->status = DONE;
						if (WEXITSTATUS(status) == 127)
							cur_job->status = EXIT127;
						else
							cur_job->status = DONE;
					}
					else if(WIFSIGNALED(status)) /* Abnormal termination ex) kill %n */
						cur_job->status = TERMINATED;
				}
			}
		}
		Sigprocmask(SIG_SETMASK, &prev_one, NULL);
	}
	errno = olderrno;
	return;
}
/* $end sigchld_handler */

/* $begin sigint_handler */
/* sigint_handler - Signal handler for SIGINT */
void sigint_handler(int sig) {
	int olderrno = errno;
	Sio_puts("\n");
	struct job* fg_job = getjob_fg(jobs);
	if (fg_job == NULL)
		Sio_puts("CSE4100-SP-P2> ");
	errno = olderrno;
	return;
}
/* $end sigint_handler */

/* $begin sigtstp_handler */
/* sigtstp_handler - Signal handler for SIGTSTP */
void sigtstp_handler(int sig) {
	int olderrno = errno;
	Sio_puts("\n");
	struct job* fg_job = getjob_fg(jobs);
	if (fg_job == NULL)
		Sio_puts("CSE4100-SP-P2> ");
	errno = olderrno;
	return;
}
/* $end sigtstp_handler */