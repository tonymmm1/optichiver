/* Optichiver */
#include <dirent.h>
#include <getopt.h>
#include <mhash.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

/* Headers */
#include "jhead.h"
#include "toml.h"


/* Empty Variable Declarations */
MHASH checksum;
char 		checksum_command[]	 	= "";
char 		format_method[]			= "";
int 		hash_mode;	
int 		input_path_size;
char 		input_hash_file[]		= "";
const char 	*input_path;				/* Input path */
char 		label[]				= "";	
const char 	*output_path;				/* Output path */
int 		size;

/* Flag variables */
static int flag_custom;		/* custom 	flag */
static int flag_debug;		/* debug 	flag */
static int flag_hash;		/* hash 	flag */
static int flag_skipcheck;	/* skipcheck	flag */

/* Static Variable Declarations */
char date[] = "";
char path_buff[FILENAME_MAX]; /* path buffer */
static char *path;	/* current working path */

/*
void input_checksum_photos()
{
	struct dirent *entry = NULL;
	DIR *dp = NULL;
	
	FILE *ptr;
	
	fo
	ptr = fopen
	checksum = mhash_hmac_init(MHASH_SHA256,
}
*/

/* Cli argument output */
void usage()
{
	printf("\nOptichiver: Script for backing up to optical discs");
	printf("\narguments:");
	printf("\n\t-h,--help\tshow this help message");
	printf("\n\t--input\t\tInput path");
	printf("\n\t--output\tOutput path");
	printf("\n\t--skipcheck\tSkip system file check");
	printf("\n\t--size SIZE\tDisc size:");
	printf("\n\t\t\t  DVD\t4.7GB(default)");
	printf("\n\t\t\t  DVD-DL\t9.4GB");
	printf("\n\t\t\t  BD\t25GB");
	printf("\n\t\t\t  BD-DL\t50GB");
	printf("\n\t\t\t  BD-QL\t1000GB");
	printf("\n\t--custom CUSTOM\tCustom size:");
	printf("\n\t\t\t  (int)B");
	printf("\n\t--label LABEL\tSet disc label prefix");
	printf("\n\t--format FORMAT\tOutput file format");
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
			{"input", required_argument, 0, 'i'},
			{"output", required_argument, 0, 'o'},
			{"skipcheck", no_argument, &flag_skipcheck, 'a'},
			{"size", required_argument, 0, 'b'},
			{"custom", required_argument, &flag_custom, 'c'},
			{"label", required_argument, 0, 'd'},
			{"format", required_argument, 0, 'f'},
			{"hash", no_argument, &flag_hash, 'j'},
			{"checksum", required_argument, 0, 'e'},
			{"hashfile", required_argument, 0, 'g'},
			{"verbose", no_argument, &flag_debug, 'v'},
			{"help", no_argument, 0,'h'}
		}; 
		int option_index = 0;
		
		opt = getopt_long(argc, argv, "hvi:o::ah::beg:", long_options, &option_index);
		
		/* Terminate after end of options */
		if (opt == -1)
			break;
		
		switch (opt)
		{
			case '0':
				printf("\nERROR: Invalid input arguments");
				usage();
				break;
			case 'h':
				usage();
				break;
			case 'v':
				flag_debug = 1;
				break;
			case 'i':
				input_path = optarg;
				break;
			case 'o':
				output_path = optarg;
				break;
			case '?': 
				break;
			default:
				abort();
		}
	}

	/* Start input checksum photos thread */
	/* input_checksum_photos(); */
	
	/* Time counting end */
	time_end = time(NULL); 
	float time_total = time_end - time_start;
	printf("\nOptichiver complete in %.3f seconds\n", time_total);

	exit(0);
}	
