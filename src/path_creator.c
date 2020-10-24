#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

/* Checks if file exists and returns 0 */
int file_checker(char filepath[PATH_MAX + 1])
{
	FILE *fp;	/* file pointer */
	
	fp = fopen(filepath, "r");	/* opens path */
	if (!fp)
		return 1;
	fclose(fp);

	return 0;
}

/* Checks if path exits and returns 0 */
int path_checker(char filepath[PATH_MAX + 1])
{	
	DIR *dp;	/* directory pointer */

	dp = opendir(filepath); /* opens path */
        if (dp)
	{
        	closedir(dp); /* closes path */
		return 0;
	}
	else
		return 1;
}

/* runs path_checker() then runs mkdir() */
void path_creator(char filepath[PATH_MAX + 1], int flag_debug)
{
	int check;
	
	if (path_checker(filepath) == 1)
	{
		check = mkdir(filepath, 0750); /* makes directory filepath */
		if (!check)
		{
			if (flag_debug == 1)
			{
				printf("debug> path_creator() directory created %s\n", filepath);
			}
		}
		else
		{
			printf("\nERROR: unable to create directory %s\n", filepath);
			exit(1);
		}
	}
}
