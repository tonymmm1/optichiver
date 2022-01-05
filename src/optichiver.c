/* Optichiver */
#include <ctype.h>
#include <dirent.h>
#include <getopt.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Headers */
#include "optichiver.h"

/* Cli argument usage */
void usage()
{
    printf(
    "Optichiver: Script for backing up to optical discs"
    "\nUsage: optichiver [options] ..."
    "\n\t-h,--help\t\tShow this help message"
    "\n\t--input PATH\t\tInput path"
    "\n\t--output PATH\t\tOutput path"
    "\n\t--skipcheck\t\tSkip system file check"
    "\n\t--size SIZE\t\tDisc size:"
    "\n\t\t\t\t  DVD\t\t4.7GB(default)"
    "\n\t\t\t\t  DVD-DL\t9.4GB"
    "\n\t\t\t\t  BD\t\t25GB"
    "\n\t\t\t\t  BD-DL\t\t50GB"
    "\n\t\t\t\t  BD-QL\t\t100GB"
    "\n\t\t\t\t  (INT)\t\t(INT)B\tRequires custom flag"
    "\n\t--custom\t\tCustom size"
    "\n\t--label LABEL\t\tSet disc label prefix"
    "\n\t--format FORMAT\t\tOutput file format"
    "\n\t\t\t\t  YMD  /label/year/month/day/image.jpg"
    "\n\t\t\t\t  YM   /label/year/month/image.jpg"
    "\n\t\t\t\t  Y    /label/year/image.jpg"
    "\n\t\t\t\t  NONE(default)\t/label/image.jpg"
    "\n\t--hash\t\t\tEnable hashing"
    "\n\t--checksum CHECKSUM\tChecksum algorithms:"
    "\n\t\t\t\t  md5"
    "\n\t\t\t\t  sha1"
    "\n\t\t\t\t  ripemd160"
    "\n\t\t\t\t  blake2b512"
    "\n\t\t\t\t  blake2s256"
    "\n\t\t\t\t  sha224"
    "\n\t\t\t\t  sha256"
    "\n\t\t\t\t  sha384"
    "\n\t\t\t\t  sha512"
    "\n\t--hashfile PATH\t\tFile for storing hashes of all input files"
    "\n\t--verbose\t\tIncrease output verbosity"
    "\n");
}

/* main function */
/* handles function calls and cli input */
int main(int argc, char **argv)
{
    /* Variable Declarations */
    char    *checksum = "md5",                  /* Hash mode */ /* md5 default */
            *checksum_input,                    /* Checksum input */
            *format = "NONE",                   /* Directory format method */   /* NONE default */
            *format_input,                      /* Format input */
            input_hash_file[PATH_MAX + 1] = {}, /* Input hash file */
            input_path[PATH_MAX + 1] = {},      /* Input path */
            *label = "disc",                    /* Label */ /* disc default */
            output_path[PATH_MAX + 1] = {},     /* Output path */
            *size_input;                        /* Size input */
    size_t  size = 4.7E9;                       /* Size */  /* DVD default */

    /* Flag variables */
    static int  flag_custom = 0,        /* flag custom */
                flag_debug = 0,         /* flag debug */
                flag_hash = 0,          /* flag hash */
                flag_help = 0,          /* flag help */
                flag_skipcheck = 0;     /* flag skipcheck */

    /* Time variables */
    double time_total;                      /* time variable */
    struct timespec start, end;             /* time structs */
    clock_gettime(CLOCK_REALTIME, &start);  /* Time counting start */
    
    /* Cli arguments */
    int opt;    /* stores argument */

    while (1)
    {
        static struct option long_options[] =
        {
            {"help",        no_argument,        0, 'h'},
            {"verbose",     no_argument,        0, 'v'},
            {"input",       required_argument,  0, 'i'},
            {"output",      required_argument,  0, 'o'},
            {"skipcheck",   no_argument,        0, 'a'},
            {"size",        required_argument,  0, 'b'},
            {"custom",      no_argument,        0, 'k'},
            {"label",       required_argument,  0, 'd'},
            {"format",      required_argument,  0, 'f'},
            {"hash",        no_argument,        0, 'j'},
            {"checksum",    required_argument,  0, 'e'},
            {"hashfile",    required_argument,  0, 'g'}
        }; 
        int option_index = 0;

        opt = getopt_long(argc, argv, "hiv:o::aj::bc:defg:", long_options, &option_index);  /* store arguments */
        
        if (opt == -1)  /* Terminate after end of options */
            break;
        
        switch (opt)
        {
            case 'h':   /* help */
                flag_help = 1;
                usage();
                break;

            case 'v':   /* verbose */
                flag_debug = 1;
                printf("debug> debug mode enabled\n");
                break;

            case 'i':   /* input */
                strcpy(input_path, optarg);
                /* debug */
                if (flag_debug == 1)
                    printf("debug> input path: %s\n", input_path);
                break;

            case 'o':   /* output */
                strcpy(output_path, optarg);
                /* debug */
                if (flag_debug == 1)
                    printf("debug> output path: %s\n", output_path);
                break;

            case 'a':   /* skipcheck */
                flag_skipcheck = 1;
                /* debug */
                if (flag_debug == 1)
                    printf("debug> skipcheck: %i\n", flag_skipcheck);
                break;

            case 'b':   /* size */
                size_input = optarg;
                
                if (strcmp(size_input, "DVD") == 0)         /* DVD */
                    size = 4.7E9;
                else if (strcmp(size_input, "DVD-DL") == 0) /* DVD-DL */
                    size = 9.4E9;
                else if (strcmp(size_input, "BD") == 0)     /* BD */
                    size = 25E9;
                else if (strcmp(size_input, "BD-DL") == 0)  /* BD-DL */
                    size = 5E10;
                else if (strcmp(size_input, "BD-QL") == 0)  /* BD-QL */
                    size = 1E11;
                else if (flag_custom == 1)                  /* custom */
                {
                    if ((atoi(size_input) != 0))    /* check if input is integer */
                    {   
                        size = atoi(size_input);    /* store size char input as int */
                        if (flag_debug == 1)
                        {
                            printf("debug> optarg: %s\n", optarg);
                            printf("debug> size_input: %s\n", size_input);
                            printf("debug> size: %lu Bytes\n", size);
                        }
                    }
                    else
                    {
                        printf("\nERROR: disc size is invalid\n");
                        exit(1);
                    }
                }
                /* debug */
                if (flag_debug == 1)
                    printf("debug> size: %li\n", size);
                break;

            case 'k':   /* custom */
                flag_custom = 1;
                /* debug */
                if (flag_debug == 1)
                    printf("debug> custom: %i\n", flag_skipcheck);
                break;

            case 'd':   /* label */
                label = optarg;
                /* debug */
                if (flag_debug == 1)
                    printf("debug> label: %s\n", label);
                break;

            case 'f':   /* format */
                format_input = optarg;
                if (strcmp(format_input, "YMD") == 0)       /* YMD */
                    format = "YMD";
                else if (strcmp(format_input, "YM") == 0)   /* YM */
                    format = "YM";
                else if (strcmp(format_input, "Y") == 0)    /* Y */
                    format = "Y";
                else
                    format = "NONE";
                /* debug */
                if (flag_debug == 1)
                    printf("debug> format: %s\n", format);
                break;  

            case 'j':   /* hash */
                flag_hash = 1;
                /* debug */
                if (flag_debug == 1)
                    printf("debug> hash: %i\n", flag_hash);
                break;

            case 'e':   /* checksum */
                checksum_input = optarg;
                if (flag_hash == 1)
                {
                    if (strcmp(checksum_input, "md5") == 0)             /* md5 */
                        checksum = "md5";
                    else if (strcmp(checksum_input, "sha1") == 0)       /* sha1 */
                        checksum = "sha1";
                    else if (strcmp(checksum_input, "ripemd160") == 0)  /* ripemd160 */
                        checksum = "ripemd160";
                    else if (strcmp(checksum_input, "blake2b512") == 0) /* blake2b512 */
                        checksum = "blake2b512";
                    else if (strcmp(checksum_input, "blake2s256") == 0) /* blake2s256 */
                        checksum = "blake2s256";
                    else if (strcmp(checksum_input, "sha224") == 0)     /* sha224 */
                        checksum = "sha224";
                    else if (strcmp(checksum_input, "sha256") == 0)     /* sha256 */
                        checksum = "sha256";
                    else if (strcmp(checksum_input, "sha384") == 0)     /* sha384 */
                        checksum = "sha384";
                    else if (strcmp(checksum_input, "sha512") == 0)     /* sha512 */
                        checksum = "sha512";
                    else
                    {
                        printf("\nERROR: checksum is invalid\n");
                        exit(1);
                    }

                    /* debug */
                    if (flag_debug == 1)
                        printf("debug> checksum: %s\n", checksum);
                }
                break;

            case 'g':   /* hashfile */
                strcpy(input_hash_file, optarg);
                /* debug */
                if (flag_debug == 1)
                    printf("debug> hashfile: %s\n", input_hash_file);
                break;

            case '?': 
                break;

            default:
                usage();
        }
    }

    if (!flag_help)
    {
        if  (output_path[0] != '\0')    /* create output path */
            path_creator(output_path, flag_debug);

        /* debug */
        if (flag_debug == 1)
            printf("\ndebug> optichiver freespace_checker() call\n");

        if (flag_skipcheck == 0)    /* freespace checker */
            if (freespace_checker(input_path, output_path, flag_debug) != 0)
            {
                printf("\nERROR: not enough freespace in output path: %s\n", output_path);
                exit(1);
            }

        /* debug */
        if (flag_debug == 1)
            printf("\ndebug> optichiver hasher() call\n");

        if (flag_hash == 1 && input_path[0] != '\0' && input_hash_file[0] != '\0')  /* input file hasher */
        {
            file_header(input_hash_file);
            hasher(input_path, checksum, input_hash_file, 1, flag_debug);
        }

        /* debug */
        if (flag_debug == 1)
            printf("\ndebug> optichiver file_sorter() call\n");

        if (input_path[0] != '\0' && output_path[0] != '\0' && format[0] != '\0')   /* file_sorter() */
            file_sorter(input_path, output_path, size, format, label, flag_debug);
        
        if (flag_hash == 1 && output_path[0] != '\0')   /* output file hasher */
            output_hasher(output_path, checksum, flag_debug);

        clock_gettime(CLOCK_REALTIME, &end);    /* Time counting end */
        time_total = (end.tv_sec - start.tv_sec) + 
            (end.tv_nsec - start.tv_nsec) / 1E9;
        printf("\nOptichiver complete in %.3f seconds\n", time_total);
    }   
    return 0;
}   
