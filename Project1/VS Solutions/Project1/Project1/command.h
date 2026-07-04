#ifndef __COMMAND_H__
#define __COMMAND_H__

/* Define command prototype */
typedef void (*cmd_func)(int argc, char** argv);

struct command {
	char* name; /* Command name */
	cmd_func func; /* Actual command function */
};

/* Array of commands as command table */
extern struct command command_table[];

/* Execute the command mappped to name */
extern void execute_command(char* command_name);

#endif