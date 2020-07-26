#ifndef OPTICHIVER_H
#define OPTICHIVER_H

#include "sorter.c"
#include "hasher.c"

/* sorter.c */
void file_sorter(char *input_file_path, char *output_file_path, size_t size, char *format, char *label, int flag_debug);

/* hasher.c */
void hasher (char *filepath, char *checksum, char *hash_file, int flag_debug);

#endif
