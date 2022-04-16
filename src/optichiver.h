#ifndef OPTICHIVER_H
#define OPTICHIVER_H
#define ARG_MAX 2097152

#include "file_header.c"
#include "path_creator.c"
#include "file_copy.c"
#include "freespace.c"
#include "hasher.c"
#include "sorter.c"

extern int flag_debug;

/* file_header.c */
void file_header(char filepath[PATH_MAX]);

/* path_creator.c */
int file_checker(char filepath[PATH_MAX]);
int path_checker(char filepath[PATH_MAX]);
void path_creator(char filepath[PATH_MAX]);

/* file_copy.c */
void file_copy(char input_file_path[PATH_MAX], char output_file_path[PATH_MAX]);

/* freespace.c */
int freespace_checker(char input_file_path[PATH_MAX], char output_file_path[PATH_MAX]);

/* hasher.c */
void hasher (char filepath[PATH_MAX], char *checksum, char hashfile[PATH_MAX], int path_abs);
void output_hasher (char filepath[PATH_MAX], char *checksum);

/* sorter.c */
void file_sorter(char input_file_path[PATH_MAX], char output_file_path[PATH_MAX], size_t size, char *format, char *label);

#endif
