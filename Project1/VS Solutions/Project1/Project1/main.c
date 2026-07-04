#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include "command.h"
int main(int argc, char** argv) {
	/* Set time as random seed for list_shuffle */
	srand((unsigned int)time(NULL));
	char command[128] = { '\0', };
	while (true) {
		/* Break or ignore certain commands */
		if (fgets(command, sizeof(command), stdin) == NULL) break;
		if (command[0] == '\n') continue;
		execute_command(command);
	}
	return 0;
}