/* Sorter */

/* Libraries */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define ARG_MAX 2097152

/* Checks if path exits and returns 0 */
int path_checker(char *filepath)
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
void path_creator(char *filepath, int flag_debug)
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

/* runs cp to copy file */
void file_copy(char *input_file, char *output_path)
{
	FILE *fpcommand;	/* command file pointer	*/
	char command[ARG_MAX];	/* command string */
	char *cpcmd = "cp ";
	/* builds command string */
	/* cp input_file output_file */
	strcpy(command, cpcmd);
	strcat(command, input_file);
	strcat(command, " ");
	strcat(command, output_path);

	fpcommand = popen(command, "r"); /* runs command string in read mode */
	if (fpcommand == NULL)
	{
		printf("\nERROR: failed to run cp\n");
		exit(1);
	}

	pclose(fpcommand); /* closes command process */
}

/* gets size of file */
size_t file_sizer(char *filepath, int flag_debug)
{
	struct stat st;
	if (flag_debug == 1)
	{
		printf("debug> file_sizer()\tfilepath value:  %s\n", filepath);
		printf("debug> file_sizer()\tfilepath length: %ld\n", strlen(filepath));
	}

	if (stat(filepath, &st) != 0)
	{
		printf("\nERROR: failed to get size of %s\n", filepath);
		exit(1);
	}
	return st.st_size; /* returns size of file in bytes */
}

/* extracts exif tag datetime from file */
char *file_datetime(char *filepath, int flag_debug)
{
	size_t n;							/* loop variable */
	static char datetime[1024];				 	/* stores date and year of program */
	FILE *fpcommand;						/* command file pointer */
	char command[ARG_MAX];						/* command string */
	char *exifv2 = "exiv2 -g Exif.Image.DateTimeOriginal -Pv ";	/* exiv2 command string */
	strcpy(command, exifv2);					/* appends exifv2 command */
	strcat(command, filepath);					/* appends filename to command */

       	fpcommand = popen(command, "r");	/* runs command string with read mode */
	if(fpcommand == NULL)
	{
		if (flag_debug == 1)
			printf("\nERROR: file_datetime()\tfailed to run exifv2\n");	
		else
			printf("\nERROR: failed to run exifv2\n");
		exit(1);
	}

	while ((n = fread(datetime, 1, sizeof(datetime), fpcommand)) != 0) /* reads in command output */
	{
		/* debug */
		if (flag_debug == 1)
			printf("debug> file_datetime()\tdatetime: %s\n", datetime);
	}

	pclose(fpcommand); /* closes command process */
	return datetime; /* returns datetime */
}

/* sorts files into directories specified by input size */
void file_sorter(char *input_file_path, char *output_file_path, size_t size, char *format, char *label, int flag_debug)
{
	/* directory variables */
        DIR *dir;				/* directory pointer */
        struct dirent *ent;			/* dirent object */
        char path_buff[PATH_MAX + 1];		/* stores file path */

	/* output folder variables */
	size_t folder_size = 0;						/* folder size */
	int folder = 1;							/* folder counter */
	char folder_path[PATH_MAX + 1], 				/* folder path */
	     folder_path_year[PATH_MAX + 1],				/* folder path year */ 
	     folder_path_month[PATH_MAX + 1], 				/* folder path month */
	     folder_path_day[PATH_MAX + 1], 				/* folder path day */
	     folder_path_NONE[PATH_MAX + 1]; 				/* folder path NONE */
	char folder_buffer[PATH_MAX + 1 - strlen(folder_path)];		/* folder count buffer */

	/* file variables */
	size_t check_size;						/* check variables */
	char *check, *check_year, *check_month, *check_day;		/* check variables */
	size_t file_size = 0;						/* file size */
	char *file_date = "", *file_year, *file_month, *file_day;	/* file metadata */

	dir = opendir(input_file_path);        /* opens input file path */
        if (!dir)
                return;

        while ((ent = readdir(dir)) != NULL)
        {
                if (strcmp(ent->d_name, ".") != 0 && strcmp(ent->d_name, "..") != 0)
                {
			if (ent -> d_type == DT_REG) /* run only for files */
			{
				/* debug */
				if (flag_debug == 1)
				{
					/* print arbitrary line of separation */
					printf("\n-------------------------------------------------------------------------------------------------------------------------------------------------\n");
					printf("%s\n", ent -> d_name);
				}

				/* output path */
				strcpy(folder_path, output_file_path);	/* copies output file path */
				path_creator(folder_path, flag_debug);	/* creates output file path */

				/* input path */
				strcpy(path_buff, input_file_path);	/* copies input_file_path to path_buff */
				strcat(path_buff, "/");                 /* appends / to path_buff */
				strcat(path_buff, ent -> d_name);       /* appends file name to path_buff/ */

				/* debug */
				if (flag_debug == 1)
				{
					printf("\ndebug> file_sorter()\tfull path: %s\n", path_buff);
					printf("debug> file_sorter()\tdirectory_recursion\n");
				}

				/* recursive call */
				file_sorter(path_buff, output_file_path, size, format, label, flag_debug);
				
				/* check for format to extract exif tags */
				if (!(strcmp(format, "NONE") == 0))
					if((check = file_datetime(path_buff, flag_debug)) != NULL)
						file_date = check;
						
				/* debug */
				if (flag_debug == 1)
				{
					printf("debug> file_sorter()\tentry: %s\n", ent -> d_name);
					printf("debug> file_sorter()\tfile date: %s\n", file_date);
				}
				
				if (file_date != NULL)
				{
					if ((check_year = strtok(file_date, ":")) != NULL)
						file_year = check_year;				/* file date */
					else 
						file_year = NULL;
					if ((check_month = strtok(0, ":")) != NULL)
						file_month = check_month;			/* file month */
					else 
						file_month = NULL;
					if ((check_day = strtok(0, ": ")) != NULL)
						file_day = check_day;				/* file day */
					else
						file_day = NULL;

					/* debug */	
					if (flag_debug == 1)
					{
						printf("debug> file_sorter()\tfile year:  %s\n", file_year);
						printf("debug> file_sorter()\tfile month: %s\n", file_month);
						printf("debug> file_sorter()\tfile day:   %s\n", file_day);
					}
				}
				
				if ((check_size = file_sizer(path_buff, flag_debug)) != 0)
				{
					file_size = check_size;		/* stores file size in bytes */
					if (file_size > size) /* checks if file size is greater than input size */
					{
						printf("\nERROR: file is greater than input size\n\tinput size: %ld\n\tfile size:  %ld\n", size, file_size);
						exit(1);
					}

					folder_size += file_size;	/* stores folder size by appending file size */
				}

				/* debug */
				if (flag_debug == 1)
				{	
					printf("debug> file_sorter()\tfile size: %ld bytes\n", file_size); 	/* file size */
					/* folder_path = /output_file_path/folder */
					printf("folder_path line: %d path: %s\n", __LINE__, folder_path);
				}
			
				/* creates folder name label_0000 */
				strcat(folder_path, "/");
				strcat(folder_path, label);
				if (folder < 10)
					strcat(folder_path, "000");
				else if (folder > 10 && folder < 100)
					strcat(folder_path, "00");
				else if (folder > 100 && folder < 1000)
					strcat(folder_path, "0");
				sprintf(folder_buffer, "%d", folder);
				strcat(folder_path, folder_buffer);
				path_creator(folder_path, flag_debug);

				/* increment folder counter if size is met */
				if (folder_size + file_size > size)
				{
					folder += 1;	/* increment folder count */
					if (flag_debug == 1)
						printf("debug> file_sorter()\tfolder counter: %d\n", folder);
					/* creates folder name label_0000 */
					strcat(folder_path, "/");
					strcat(folder_path, label);
					if (folder < 10)
						strcat(folder_path, "000");
					else if (folder > 10 && folder < 100)
						strcat(folder_path, "00");
					else if (folder > 100 && folder < 1000)
						strcat(folder_path, "0");
					sprintf(folder_path, "%d", folder + 1);
					strcat(folder_path, folder_buffer);
					path_creator(folder_path, flag_debug);
					folder_size = 0;
				}

				/* debug */
				if (flag_debug == 1)
					/* folder_path = /output_file_path/folder */
					printf("folder_path line: %d path: %s\n", __LINE__, folder_path);


				/* YMD - Y */
				if ((strcmp(format, "YMD") == 0) || (strcmp(format, "YM") == 0) || (strcmp(format, "Y") == 0))
				{
					/* creates directory string */
					/* /output/label/year */
					if (file_year != NULL)
					{
						/* creates folder_path_year */
						strcpy(folder_path_year, folder_path);	
						strcat(folder_path_year, "/");
						strcat(folder_path_year, file_year);
						path_creator(folder_path_year, flag_debug);

						/* debug */
						if (flag_debug == 1)
							/* folder_path = /output_file_path/folder/year */
							printf("folder_path line: %d path: %s\n", __LINE__, folder_path_year);
					}
					/* /output/label/year/month */
					if (file_month != NULL)
					{
						/* creates folder_path_month */
						strcpy(folder_path_month, folder_path_year);	
						strcat(folder_path_month, "/");
						strcat(folder_path_month, file_month);
						if ((strcmp(format, "YMD") == 0) || (strcmp(format, "YM") == 0))
							path_creator(folder_path_month, flag_debug);

						/* debug */
						if (flag_debug == 1)
							/* folder_path = /output_file_path/folder/year/month */
							printf("folder_path line: %d path: %s\n", __LINE__, folder_path_month);
						
						if (strcmp(format, "Y") == 0)
							file_copy(path_buff, folder_path_year);		/* copies input file to output folder */
						else if (strcmp(format, "YM") == 0)
							file_copy(path_buff, folder_path_month);	/* copies input file to output folder */

						/* /output/label/year/month/day */
						if (file_day != NULL)
						{
							/* creates folder_path_month */
							strcpy(folder_path_day, folder_path_month); 
							strcat(folder_path_day, "/");
							strcat(folder_path_day, file_day);
							if (strcmp(format, "YMD") == 0)
								path_creator(folder_path_day, flag_debug);

							/* debug */
							if (flag_debug == 1)
								/* folder_path = /output_file_path/folder/year/month/day */
								printf("folder_path line: %d path: %s\n", __LINE__, folder_path_day);

							if (strcmp(format, "YMD") == 0)
								file_copy(path_buff, folder_path_day);	/* copies input file to output folder */
						}
						else
						{	
							/* creates folder_path_NONE */
							strcpy(folder_path_NONE, folder_path); 
							strcat(folder_path_NONE, "/");
							strcat(folder_path_NONE, "NONE");
							path_creator(folder_path_NONE, flag_debug);
																	 
							/* debug */
							if (flag_debug == 1)
								printf("folder_path line: %d path: %s\n", __LINE__, folder_path_NONE);
																	 
							file_copy(path_buff, folder_path_NONE);	/* copies input file to output folder */
						}
					}
					else
					{
						/* creates folder_path_NONE */
						strcpy(folder_path_NONE, folder_path); 
						strcat(folder_path_NONE, "/");
						strcat(folder_path_NONE, "NONE");
						path_creator(folder_path_NONE, flag_debug);

						/* debug */
						if (flag_debug == 1)
							/* folder_path = /output_file_path/folder/NONE */
							printf("folder_path line: %d path: %s\n", __LINE__, folder_path_NONE);

						file_copy(path_buff, folder_path_NONE);	/* copies input file to output folder */
					}
				}

				/* NONE */
				else if (strcmp(format, "NONE") == 0)
				{
					/* debug */
					if (flag_debug == 1)
						/* folder_path = /output_file_path/folder */
						printf("folder_path line: %d path: %s\n", __LINE__, folder_path);

					file_copy(path_buff, folder_path);	/* copies input file to output folder */
				}

				if (file_size != 0)
					folder_size += file_size;	/* stores folder size by appending file size */
			}
                }

		/* debug */
		if (flag_debug == 1)
			/* print arbitrary line separator */
			printf("-------------------------------------------------------------------------------------------------------------------------------------------------\n");
        }
        closedir(dir);  /* closes directory buffer */
}
