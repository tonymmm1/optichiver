/* Optichiver */
#include <ctype.h>
#include <dirent.h>
#include <getopt.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

/* Headers */
#include "jhead.h"
#include "toml.h"


/* Empty Variable Declarations */
char			*checksum;				/* Hash mode */
char			*checksum_command;	 		/* Hash command */
int			input_path_size;			/* Input path size */
char			*input_hash_file;			/* Input hash file */
char			*input_path;				/* Input path */
char			*label;					/* Label */
char			*format;				/* Directory format method */
char			*output_path;				/* Output path */
unsigned long long int	size;					/* Size */

/* Flag variables */
static int flag_debug;		/* debug 	flag */
static int flag_hash;		/* hash 	flag */
static int flag_skipcheck;	/* skipcheck	flag */

/* Static Variable Declarations */
/*char date[] = "";*/
char path_buff[FILENAME_MAX]; /* path buffer */
static char *path;	/* current working path */


/* Input checksum photos thread */
void input_checksum_photos(const char *input_path)
{	
	/* Directory variables */
	struct dirent *dp;
	DIR *dir = opendir(input_path);
	FILE *ptr;
	
	/* Hashing variables */
	if(!dir)
		return;

	while ((dp = readdir(dir)) != NULL)
	{
		/* debug */
		if (flag_debug == 1)
		{
			printf("debug> input file path:\n");
			printf("debug> %s\n", dp->d_name);
		}
	
		ptr = fopen(dp,"rb");
		fread()
	}

	closedir(dir);
}

/* Cli argument output */
void usage()
{
	printf("\nOptichiver: Script for backing up to optical discs");
	printf("\narguments:");
	printf("\n\t-h,--help\tShow this help message");
	printf("\n\t--input\t\tInput path");
	printf("\n\t--output\tOutput path");
	printf("\n\t--skipcheck\tSkip system file check");
	printf("\n\t--size\t\tDisc size:");
	printf("\n\t\t\t  DVD\t\t4.7GB(default)");
	printf("\n\t\t\t  DVD-DL\t9.4GB");
	printf("\n\t\t\t  BD\t\t25GB");
	printf("\n\t\t\t  BD-DL\t\t50GB");
	printf("\n\t\t\t  BD-QL\t\t1000GB");
	printf("\n\t\t\t  (INT)\t\t(INT)B");
	printf("\n\t--custom\tCustom size");
	printf("\n\t--label\t\tSet disc label prefix");
	printf("\n\t--format\tOutput file format");
	printf("\n\t\t\t  YMD  /label/year/month/day/image.jpg");
	printf("\n\t\t\t  YM   /label/year/month/image.jpg");
	printf("\n\t\t\t  Y    /label/year/image.jpg");
	printf("\n\t\t\t  NONE(default)\t/label/image.jpg");
	printf("\n\t--hash\t\tEnable hashing");
	printf("\n\t--checksum\tChecksum algorithm:");
	printf("\n\t\t\t  blake2");
	printf("\n\t\t\t  md5");
	printf("\n\t\t\t  sha1");
	printf("\n\t\t\t  sha224");
	printf("\n\t\t\t  sha256");
	printf("\n\t\t\t  sha384");
	printf("\n\t\t\t  sha512");
	printf("\n\t--hashfile\tInput hash file");
	printf("\n\t--verbose\tIncrease output verbosity");
	printf("\n");
}

int main(int argc, char **argv){
	char *size_input;
	char *format_input;
	char *checksum_input;
	
	/* Time counting start */
	time_t time_start;
	time_t time_end;
	time_start = time(NULL);
	
	printf("Optichiver\n");

	/* Set current working directory */
	path = getcwd(path_buff, FILENAME_MAX); 
	
	/* Cli arguments */
	int opt;

	while (1)
	{
		static struct option long_options[] =
		{
			{"help", no_argument, 0,'h'},
			{"verbose", no_argument, 0, 'v'},
			{"input", required_argument, 0, 'i'},
			{"output", required_argument, 0, 'o'},
			{"skipcheck", no_argument, 0, 'a'},
			{"size", required_argument, 0, 'b'},
			{"label", required_argument, 0, 'd'},
			{"format", required_argument, 0, 'f'},
			{"hash", no_argument, 0, 'j'},
			{"checksum", required_argument, 0, 'e'},
			{"hashfile", required_argument, 0, 'g'}
		}; 
		int option_index = 0;
		
		opt = getopt_long(argc, argv, "hiv:o::aj::bc:defg:", long_options, &option_index);
		
		/* Terminate after end of options */
		if (opt == -1)
			break;
		
		switch (opt)
		{
			/* help */
			case 'h':
				usage();
				break;

			/* verbose */
			case 'v':
				flag_debug = 1;
				printf("debug> debug mode enabled\n");
				break;

			/* input */
			case 'i':
				input_path = optarg;
				/* debug */
				if (flag_debug == 1)
					printf("debug> input path: %s\n", input_path);
				break;

			/* output */
			case 'o':
				output_path = optarg;
				/* debug */
				if (flag_debug == 1)
					printf("debug> output path: %s\n", output_path);
				break;

			/* skipcheck */
			case 'a':
				flag_skipcheck = 1;
				/* debug */
				if (flag_debug == 1)
					printf("debug> skipcheck: %i\n", flag_skipcheck);
				break;

			/* size */
			case 'b':
				size_input = optarg;
				
				if (strcmp(size_input, "DVD") == 0)
					size = 4.7E9;
				else if (strcmp(size_input, "DVD-DL") == 0)
					size = 9.4E9;
				else if (strcmp(size_input, "BD") == 0)
					size = 25E9;
				else if (strcmp(size_input, "BD-DL") == 0)
					size = 5E10;
				else if (strcmp(size_input, "BD-QL") == 0)
					size = 1E11;
				else
				{
					/* check if input is integer */
					if ((atoi(size_input) != 0))
					{	
						size = atoi(size_input);
						if (flag_debug == 1)
						{
							printf("debug> optarg: %s\n", optarg);
							printf("debug> size_input: %s\n", size_input);
							printf("debug> size: %llu Bytes\n", size);
						}
					}
					else
					{
						printf("\nERROR: disc size is invalid\n");
						exit(1);
					}
				}
				break;

			/* label */
			case 'd':
				label = optarg;
				break;

			/* format */
			case 'f':
				format_input = optarg;
				if (strcmp(format_input, "YMD") == 0)
					format = "YMD";
				else if (strcmp(format_input, "YM") == 0)
					format = "YM";
				else if (strcmp(format_input, "Y") == 0)
					format = "Y";
				else
					format = "NONE";
				break;	

			/* hash */
			case 'j':
				flag_hash = 1;
				break;

			/* checksum */
			case 'e':
				checksum_input = optarg;
				if (flag_hash == 1)
				{
					
					if (strcmp(checksum_input, "blake2") == 0)
					{
						checksum 		= "blake2";
						checksum_command	= "b2sum";
					}
					else if (strcmp(checksum_input, "md5") == 0)
					{
						checksum		= "md5";
						checksum_command	= "md5sum";
					}
					else if (strcmp(checksum_input, "sha1") == 0)
					{
						checksum		= "sha1";
						checksum_command	= "sha1sum";
					}
					else if (strcmp(checksum_input, "sha224") == 0)
					{
						checksum 		= "sha224";
						checksum_command	= "sha224sum";
					}
					else if (strcmp(checksum_input, "sha256") == 0)
					{
						checksum 		= "sha256";
						checksum_command	= "sha256sum";
					}
					else if (strcmp(checksum_input, "sha384") == 0)
					{
						checksum 		= "sha384";
						checksum_command	= "sha384sum";
					}
					else if (strcmp(checksum_input, "sha512") == 0)
					{
						checksum		= "sha512";
						checksum_command	= "sha512sum";
					}
					else
					{
						printf("\nERROR: checksum input invalid\n");
						exit(1);
					}

					/* debug */
					if (flag_debug == 1)
					{
						printf("debug> checksum: %s\n", checksum);
						printf("debug> command: %s\n", checksum_command);
					}
				}
				break;

			/* hashfile */
			case 'g':
				input_hash_file = optarg;
				break;

			case '?': 
				break;

			default:
				exit(1);
		}
	}
	/* Start input checksum photos thread */
	/*if (flag_checksum == 1 && input_path != NULL)
		input_checksum_photos(input_path);*/

	if (opt == 0)
	{
		/* Time counting end */
		time_end = time(NULL); 
		float time_total = time_end - time_start;
		printf("\nOptichiver complete in %.3f seconds\n", time_total);
	}
	exit(0);
}	
