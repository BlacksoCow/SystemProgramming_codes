/* $begin shellmain */
#include "myshell.h"
#include "csapp.h"
#include <errno.h>

int main(int argc, char** argv) {
	/* Command line */
	char cmdline[MAXLINE];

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

	char* argv[MAXARGS];        /* Argument list execvp() */
	char buf[MAXLINE];          /* Holds modified command line */
	int bg;                     /* Should the job run in bg or fg? */
	pid_t pid;                  /* Process id */

	int pipe_fds[2];            /* Holds file descriptor number in kernel */
	int prev_fd = STDIN_FILENO; /* Previous file desctriptor */


	/* Tokenize command line by pipe and execute */
	char* ptr = strtok(cmdline, "|");
	while (ptr) {
		cmd_pipe[pipe_argc++] = ptr;
		ptr = strtok(NULL, "|");
	}

	/* Execute for every tokenized command */
	for (int i = 0; i < pipe_argc; i++) {
		/* Parse command and ignore empty command */
		strcpy(buf, cmd_pipe[i]);
		bg = parseline(buf, argv);
		if (argv[0] == NULL)
			return;

		/* Execute single builtin command and immediately return */
		if (pipe_argc == 1 && builtin_command(argv))
			return;

		/* Pipe in kernel when next command exists */
		if (i < pipe_argc - 1) {
			if (pipe(pipe_fds) < 0) {
				fprintf(stderr, "Pipe error: %s", strerror(errno));
				exit(0);
			}
		}

		/* Child process */
		if ((pid = fork()) == 0) {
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
			if (execvp(argv[0], argv) < 0) {
				printf("%s: Command not found.\n", argv[0]);
				exit(0);
			}
		}

		/* Parent process */
		/* Exit when fork failed */
		if (pid < 0) {
			fprintf(stderr, "Fork error: %s", strerror(errno));
			exit(0);
		}
		
		/* Close prev_fd and restore new one */
		if (prev_fd != STDIN_FILENO)
			close(prev_fd);
		if (i < pipe_argc - 1) {
			close(pipe_fds[1]);
			prev_fd = pipe_fds[0];
		}
	}

	/* Close last previous file descriptor */
	if (prev_fd != STDIN_FILENO)
		close(prev_fd);

	/* Parent waits for foreground job to terminate */
	if (!bg) {
		int status;
		/* Reap every zombie child process */
		while (wait(&status) > 0);
	}
	else /* When there is background process! */
		printf("%d %s\n", pid, cmdline);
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
	return 0; /* Not a builtin command */
}
/* $end eval */

/* $begin parseline */
/* parseline - Parse the command line and build the argv array */
int parseline(char* buf, char** argv) {
	char* delim;         /* Points to first space delimiter */
	int argc;            /* Number of args */
	int bg;              /* Background job? */

	buf[strlen(buf) - 1] = ' ';  /* Replace trailing '\n' with space */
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

	if (argc == 0)  /* Ignore blank line */
		return 1;

	/* Should the job run in the background? */
	if ((bg = (*argv[argc - 1] == '&')) != 0)
		argv[--argc] = NULL;

	return bg;
}
/* $end parseline */