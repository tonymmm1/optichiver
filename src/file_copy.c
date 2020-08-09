#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* runs cp to copy file */
void file_copy(char input_file_path[PATH_MAX + 1], char output_file_path[PATH_MAX + 1])
{
	FILE *fpcommand;	/* command file pointer	*/
	char command[ARG_MAX];	/* command string */
	char *cpcmd = "cp ";
	/* builds command string */
	/* cp input_file output_file */
	strcpy(command, cpcmd);
	strcat(command, input_file_path);
	strcat(command, " ");
	strcat(command, output_file_path);

	fpcommand = popen(command, "r"); /* runs command string in read mode */
	if (fpcommand == NULL)
	{
		printf("\nERROR: failed to run cp\n");
		exit(1);
	}

	pclose(fpcommand); /* closes command process */
}
