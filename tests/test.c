/* Testing suite for optichiver */

/* Libraries */
#include <stdio.h>
#include <string.h>

/* Headers */
#include "../src/optichiver.h"

/* executes command */
int execute_command(char *command) {
	FILE *fpcommand;
	fpcommand = popen(command, "r");
	if (!fpcommand)
		return 1;

	if (pclose(fpcommand) == -1)
		return 1;
	return 0;
}

int create_photos() {
	char command_convert[ARG_MAX], 
		 command_jhead[ARG_MAX];
	char *filename = "tests/tmp/input/test.jpg";
	char *convert = "convert -size 32x32 xc:white ";
	char *jhead = "jhead -mkexif ";
	char buf[PATH_MAX] = {0} ; //buffer
	/* build convert command */
	strcpy(command_convert, convert);
	strcat(command_convert, filename);
	/* build jhead command */
	strcpy(command_jhead, jhead);
	strcat(command_jhead, filename);

	memset(buf, 0, sizeof(buf));
	strncpy(buf, "tests/tmp", sizeof(buf));
	path_creator(buf, 0);


	memset(buf, 0, sizeof(buf));
	strncpy(buf, "tests/tmp/input", sizeof(buf));
	path_creator(buf, 0);

	if (execute_command(command_convert) == 1)
		return 1;
	if (execute_command(command_jhead) == 1)
		return 1;

	return 0;
}

int optichiver_exec() {
	char optichiver_command[ARG_MAX],
		chmod_command[ARG_MAX];

	strcpy(optichiver_command, "./optichiver --input tests/tmp/input --output tests/tmp/output --format YMD --hash --checksum sha256 --hashfile tests/tmp/test.txt --verbose");
	strcpy(chmod_command, "chmod +x optichiver");

	/* chmod +x */
	if (execute_command(chmod_command) == 1)
		return 1;

	/* optichiver */
	if (execute_command(optichiver_command) == 1) 
		return 1;
	return 0;
}

int main() {	
	/* Unicode variables */
	char	*unicode_check_mark = "\xE2\x9C\x93",	/* check mark U+2713 */
		*cross_mark = "X",		/* cross mark */
		buf[PATH_MAX] = {0}; //buffer
	/* Checker variables */
	int	    check_photos = 0,
		    check_optichiver_exists = 0,
		    check_optichiver_exec = 0,
		    failures = 0;	/* stores number of failures */

	/* create_photos() */
	check_photos = create_photos();
	if (check_photos == 0)
		printf("create photos:\t\t[%s]\n", unicode_check_mark);
	else if (check_photos == 1) {
		printf("create photos:\t\t[%s]\n", cross_mark);
		printf("ERROR: failed to create photos\n");
		failures+=1;
	}

	/* optichiver_exists() */

	memset(buf, 0, sizeof(buf));
	strncpy(buf, "optichiver", sizeof(buf));
	check_optichiver_exists = file_checker(buf);

	if (check_optichiver_exists == 0)
		printf("optichiver exists:\t[%s]\n", unicode_check_mark);
	else if (check_optichiver_exists == 1) {
		printf("optichiver exists:\t[%s]\n", cross_mark);
		failures+=1;
	}
		
	/* optichiver_exec() */
	check_optichiver_exec = optichiver_exec();
	if (check_optichiver_exec == 0)
		printf("optichiver exec:\t[%s]\n", unicode_check_mark);
	else if (check_optichiver_exec == 1) {
		printf("optichiver exec:\t[%s]\n", cross_mark);
		failures+=1;
	}

	if (failures == 0)
		return 0;
	else {
		printf("Failures:\t\t%d\n", failures);
		return 1;
	}
}
