/* Testing suite for optichiver */

/* Libraries */
#include <stdio.h>
#include <string.h>

/* Headers */
#include "../src/optichiver.h"

int flag_debug = 0;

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
	char buf[PATH_MAX] = {0} ; /* buffer */
	char command[ARG_MAX] = {0};
	char *filepath = "tests/tmp/input/";
	int i;

	/* create path */
	memset(buf, 0, sizeof(buf)); /* clear buffer */
	strncpy(buf, "tests/tmp", sizeof(buf));
	path_creator(buf); /* create path */
	memset(buf, 0, sizeof(buf)); /* clear buffer */
	strncpy(buf, "tests/tmp/input", sizeof(buf));
	path_creator(buf); /* create path */

	for (i = 0; i < 10; i++) {	/* create multiple images */
		/* convert to create image */
		memset(command, 0, sizeof(command));
		snprintf(command, sizeof(command), "convert -size 32x32 xc:white %sphoto%d.jpg", filepath, i);
		if (execute_command(command) == 1)
			return 1;
		/* jhead to add exif */
		memset(command, 0, sizeof(command));
		snprintf(command, sizeof(command), "jhead -mkexif %sphoto%d.jpg", filepath, i);
		if (execute_command(command) == 1)
			return 1;
	}

	return 0;
}

int optichiver_exec() {
	char command[ARG_MAX] = {0};

	strcpy(command, "chmod +x optichiver");

	/* chmod +x */
	if (execute_command(command) == 1)
		return 1;

	memset(command, 0, sizeof(command)); /* clear buffer */
	strncpy(command, "./optichiver --input tests/tmp/input --output tests/tmp/output/YMD --format YMD --hash --checksum sha256 --hashfile tests/tmp/hashes.txt", sizeof(command));
	/* optichiver */
	if (execute_command(command) == 1)
		return 1;
	return 0;
}

int main() {
	/* Unicode variables */
	char *unicode_check_mark = "\xE2\x9C\x93",	/* check mark U+2713 */
		*cross_mark = "X",						/* cross mark */
		buf[PATH_MAX] = {0};					/* buffer */
	int failures = 0;							/* stores number of failures */

	/* optichiver_exists() */
	memset(buf, 0, sizeof(buf));
	strncpy(buf, "optichiver", sizeof(buf));

	if (file_checker(buf) == 0)
		printf("optichiver exists:\t[%s]\n", unicode_check_mark);
	else {
		printf("optichiver exists:\t[%s]\n", cross_mark);
		failures++;
		exit(1);
	}

	/* create_photos() */
	if (create_photos() == 0)
		printf("create photos:\t\t[%s]\n", unicode_check_mark);
	else {
		printf("create photos:\t\t[%s]\n", cross_mark);
		printf("ERROR: failed to create photos\n");
		failures++;
		exit(1);
	}

	/* optichiver_exec() */
	if (optichiver_exec() == 0)
		printf("optichiver exec:\t[%s]\n", unicode_check_mark);
	else {
		printf("optichiver exec:\t[%s]\n", cross_mark);
		failures++;
		exit(1);
	}

	if (failures != 0)
		printf("Failures:\t\t%d\n", failures);

	return 0;
}
