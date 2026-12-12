#ifndef OPTICHIVER_H
#define OPTICHIVER_H

#include <glib.h>
#include <openssl/evp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>

typedef struct {
	const char *input;
	const char *output;
	const char *hashfile;
	const char *label;
	const char *checksum;
	const EVP_MD *digest;
	uint64_t capacity;
	unsigned date_levels;
	bool skip_check;
	bool verbose;
} Options;

typedef struct {
	char *relative;
	uint64_t size;
	dev_t device;
	ino_t inode;
	struct timespec modified;
} SourceFile;

typedef struct {
	FILE *stream;
	char *path;
} Manifest;

bool archive(const Options *options);
char *destination_path(const char *path, const char *input);
bool prepare_output(const char *path, uint64_t total, bool skip_check);
char *dated_path(const char *source, const char *relative, unsigned levels);

bool copy_file(const SourceFile *file, const char *source, const char *destination,
               const EVP_MD *digest, char *hex);
bool manifest_open(Manifest *manifest, const char *path, const char *checksum);
bool manifest_add(Manifest *manifest, const char *hex, const char *name);
bool manifest_close(Manifest *manifest, bool complete);

#endif
