/* $begin shellmain */
#include "myshell.h"
#include "csapp.h"
#include <errno.h>

int main(int argc, char** argv) {
	char cmdline[MAXLINE]; /* Command line */

	while (1) {
		/* Read */
		printf("CSE4100-SP-P2> ");
		fgets(cmdline, MAXLINE, stdin);
		if (feof(stdin))
			exit(0);

		/* Evaluate */
		eval(cmdline);
	}
}
/* $end shellmain */

/* $begin eval */
/* eval - Evaluate a command line */
void eval(char* cmdline) {
	char* argv[MAXARGS]; /* Argument list execve() */
	char buf[MAXLINE];   /* Holds modified command line */
	int bg;              /* Should the job run in bg or fg? */
	pid_t pid;           /* Process id */

	strcpy(buf, cmdline);
	bg = parseline(buf, argv);
	if (argv[0] == NULL) return; /* Ignore empty lines */

	/* exit->exit(0), &->ignore, other->run */
	if (!builtin_command(argv)) {
		/* Child process */
		if ((pid = fork()) == 0) {
			/* ex) / bin / ls ls - al & */
			if (execvp(argv[0], argv) < 0) {
				printf("%s: Command not found.\n", argv[0]);
				exit(0);
			}
		}

		/* Parent process */
		/* Exit when fork failed */
		if (pid < 0) {
			fprintf(stderr, "Fork error: %s\n", strerror(errno));
			exit(0);
		}

		/* Parent waits for foreground job to terminate */
		if (!bg) {
			int status;
			if (waitpid(pid, &status, 0) < 0) {
				fprintf(stderr, "Waitpid error: %s\n", strerror(errno));
				exit(0);
			}
		}
		else /* When there is background process! */
			printf("%d %s\n", pid, cmdline);
	}
	return;
}

/* If first arg is a builtin command, run it and return true */
int builtin_command(char** argv) {
	if (!strcmp(argv[0], "cd")) { /* cd command */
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

	if (!strcmp(argv[0], "exit")) /* exit command */
		exit(0);

	if (!strcmp(argv[0], "&")) /* Ignore singleton & */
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
	while ((delim = strchr(buf, ' '))) {
		argv[argc++] = buf;
		*delim = '\0';
		buf = delim + 1;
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