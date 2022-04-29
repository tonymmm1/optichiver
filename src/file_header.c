#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <unistd.h>
#include <time.h>

/* Header */
/*
[Optichiver]
  host: 
  date: 
[hashes]
*/

/* writes file header */
void file_header(char filepath[PATH_MAX]) {
	FILE *fp;				/* file pointer */
	time_t t;				/* time_t obj */
	char datetime[100];		/* datetime */
	char hostname[150];		/* hostname */

	fp = fopen(filepath, "w");	/* opens file in write mode */
	if(!fp) {
		printf("\nERROR: Failed to open file: %s\n", filepath);
		exit(1);
	}
	
	/* Store datetime */
	t = time(NULL);
	strftime(datetime, sizeof(datetime), "%Y-%m-%d_%X", localtime(&t));

	/* Store hostname */
	gethostname(hostname, sizeof(hostname));

	/* write to file */
	fputs("[Optichiver]\n", fp);
	fprintf(fp, "  host: %s\n", hostname);
	fputs("  date: ", fp);
	fputs(datetime, fp);
	fputs("\n[hashes]\n", fp);

	fclose(fp);	/* close file */
}
