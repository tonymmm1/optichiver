#include "optichiver.h"

#include <dirent.h>
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

static void clear_file(void *data)
{
	SourceFile *file = data;
	g_free(file->relative);
}

static int compare_files(const void *left, const void *right)
{
	const SourceFile *a = left, *b = right;
	return strcmp(a->relative, b->relative);
}

static bool collect_directory(const char *root, const char *relative, GPtrArray *pending,
                              GArray *files, uint64_t *total, const Options *options)
{
	g_autofree char *path = g_build_filename(root, relative, NULL);
	DIR *dir = opendir(path);
	if (!dir) {
		perror(path);
		return false;
	}
	bool ok = false;
	for (;;) {
		errno = 0;
		struct dirent *entry = readdir(dir);
		if (!entry) {
			ok = errno == 0;
			if (!ok)
				perror(path);
			break;
		}
		const char *name = entry->d_name;
		if (!strcmp(name, ".") || !strcmp(name, ".."))
			continue;

		g_autofree char *child = g_build_filename(relative, name, NULL);
		g_autofree char *source = g_build_filename(root, child, NULL);
		struct stat st;
		if (lstat(source, &st) != 0) {
			perror(source);
			break;
		}
		if (S_ISDIR(st.st_mode)) {
			g_ptr_array_add(pending, g_steal_pointer(&child));
			continue;
		}
		if (!S_ISREG(st.st_mode)) {
			if (options->verbose)
				printf("Skipping non-regular file %s\n", source);
			continue;
		}

		if (st.st_size < 0) {
			fprintf(stderr, "Invalid file size: %s\n", source);
			break;
		}
		uint64_t size = (uint64_t)st.st_size;
		if (options->output && size > options->capacity) {
			fprintf(stderr, "%s exceeds the %" PRIu64 "-byte disc limit.\n",
			        source, options->capacity);
			break;
		}
		if (options->output && options->digest && !options->date_levels &&
		    (!strcmp(child, "hashes.txt") || g_str_has_prefix(child, "hashes.txt/"))) {
			fprintf(stderr, "%s conflicts with the disc manifest.\n", source);
			break;
		}
		if (size > UINT64_MAX - *total) {
			fprintf(stderr, "Total input size exceeds 64 bits.\n");
			break;
		}
		*total += size;
		SourceFile file = {g_steal_pointer(&child), size, st.st_dev, st.st_ino, st.st_mtim};
		g_array_append_val(files, file);
	}
	if (closedir(dir) != 0) {
		perror(path);
		return false;
	}
	return ok;
}

static bool collect_files(const char *root, GArray *files, uint64_t *total,
                          const Options *options)
{
	/* Keep only one directory descriptor open, even on deep trees. */
	g_autoptr(GPtrArray) pending = g_ptr_array_new_with_free_func(g_free);
	g_ptr_array_add(pending, g_strdup(""));
	while (pending->len) {
		g_autofree char *dir = g_ptr_array_steal_index_fast(pending, pending->len - 1);
		if (!collect_directory(root, dir, pending, files, total, options))
			return false;
	}
	g_array_sort(files, compare_files);
	return true;
}

static bool write_files(const Options *options, const char *input, const char *output,
                        const GArray *files, Manifest *all)
{
	Manifest manifest = {0};
	g_autofree char *disc = NULL;
	unsigned number = 0;
	uint64_t used = 0;

	for (guint i = 0; i < files->len; i++) {
		const SourceFile *file = &g_array_index(files, SourceFile, i);
		g_autofree char *source = g_build_filename(input, file->relative, NULL);
		g_autofree char *relative = NULL;
		g_autofree char *destination = NULL;

		if (output) {
			/* One counter across the entire tree. Exact fits stay on this disc. */
			if (!disc || file->size > options->capacity - used) {
				if (!manifest_close(&manifest, true))
					return false;
				g_free(disc);
				disc = g_strdup_printf("%s/%s%04u", output, options->label, ++number);
				used = 0;
				if (mkdir(disc, 0750) != 0) {
					perror(disc);
					return false;
				}
				if (options->digest) {
					g_autofree char *path = g_build_filename(disc, "hashes.txt", NULL);
					if (!manifest_open(&manifest, path, options->checksum))
						goto fail;
				}
			}
			relative = dated_path(source, file->relative, options->date_levels);
			destination = g_build_filename(disc, relative, NULL);
			if (strchr(relative, '/')) {
				g_autofree char *parent = g_path_get_dirname(destination);
				if (g_mkdir_with_parents(parent, 0750) != 0) {
					perror(parent);
					goto fail;
				}
			}
			used += file->size;
		}

		if (options->verbose)
			printf("%s -> %s\n", source, destination ? destination : all->path);
		char hex[EVP_MAX_MD_SIZE * 2 + 1];
		if (!copy_file(file, source, destination, options->digest, hex) ||
		    !manifest_add(&manifest, hex, relative) || !manifest_add(all, hex, source))
			goto fail;
	}
	return manifest_close(&manifest, true);

fail:
	return manifest_close(&manifest, false);
}

bool archive(const Options *options)
{
	g_autofree char *input = realpath(options->input, NULL);
	if (!input) {
		perror(options->input);
		return false;
	}
	g_autofree char *output = NULL;
	g_autofree char *hashfile = NULL;
	if (options->output) {
		output = destination_path(options->output, input);
		if (!output)
			return false;
	}
	if (options->hashfile) {
		hashfile = destination_path(options->hashfile, input);
		if (!hashfile)
			return false;
	}

	uint64_t total = 0;
	g_autoptr(GArray) files = g_array_new(false, false, sizeof(SourceFile));
	g_array_set_clear_func(files, clear_file);
	if (!collect_files(input, files, &total, options))
		return false;
	if (options->verbose)
		printf("%u files, %" PRIu64 " bytes\n", files->len, total);
	if (output && !prepare_output(output, total, options->skip_check))
		return false;

	Manifest all = {0};
	bool ok = !hashfile || manifest_open(&all, hashfile, options->checksum);
	if (ok)
		ok = write_files(options, input, output, files, &all);
	return manifest_close(&all, ok);
}
