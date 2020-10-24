#ifndef OPTICHIVER_H
#define OPTICHIVER_H
#define ARG_MAX 2097152

#include "file_header.c"
#include "path_creator.c"
#include "file_copy.c"
#include "freespace.c"
#include "hasher.c"
#include "sorter.c"

/* file_header.c */
void file_header(char filepath[PATH_MAX + 1]);

/* path_creator.c */
int file_checker(char filepath[PATH_MAX + 1]);
int path_checker(char filepath[PATH_MAX + 1]);
void path_creator(char filepath[PATH_MAX + 1], int flag_debug);

/* file_copy.c */
void file_copy(char input_file_path[PATH_MAX + 1], char output_file_path[PATH_MAX + 1]);

/* freespace.c */
int freespace_checker(char input_file_path[PATH_MAX + 1], char output_file_path[PATH_MAX + 1], int flag_debug);

/* hasher.c */
void hasher (char filepath[PATH_MAX + 1], char *checksum, char hashfile[PATH_MAX + 1], int path_abs, int flag_debug);
void output_hasher (char filepath[PATH_MAX + 1], char *checksum, int flag_debug);

/* sorter.c */
void file_sorter(char input_file_path[PATH_MAX + 1], char output_file_path[PATH_MAX + 1], size_t size, char *format, char *label, int flag_debug);

#endif
