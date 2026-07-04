#ifndef __MYSHELL_H__
#define __MYSHELL_H__

#define MAXARGS 128

/* Function prototypes */
void eval(char* cmdline);
int builtin_command(char** argv);
int parseline(char* buf, char** argv);

#endif