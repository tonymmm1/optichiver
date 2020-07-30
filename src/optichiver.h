#ifndef OPTICHIVER_H
#define OPTICHIVER_H

#include "sorter.c"
#include "hasher.c"

/* sorter.c */
void file_sorter(char input_file_path[PATH_MAX + 1], char output_file_path[PATH_MAX + 1], size_t size, char *format, char *label, int flag_debug);

/* hasher.c */
void hasher (char filepath[PATH_MAX + 1], char *checksum, char hashfile[PATH_MAX + 1], int flag_debug);

#endif
