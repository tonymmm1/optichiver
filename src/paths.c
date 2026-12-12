#include "optichiver.h"

#include <dirent.h>
#include <errno.h>
#include <gexiv2/gexiv2.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>

/* Resolve symlinks in the existing prefix before creating any directories. */
char *destination_path(const char *path, const char *input)
{
	g_autofree char *parent = g_strdup(path);
	g_autofree char *suffix = g_strdup("");
	g_autofree char *base = NULL;
	while (!(base = realpath(parent, NULL))) {
		if (errno != ENOENT) {
			perror(parent);
			return NULL;
		}
		g_autofree char *name = g_path_get_basename(parent);
		if (!strcmp(name, "..") || !strcmp(parent, ".")) {
			fprintf(stderr, "Cannot resolve destination %s\n", path);
			return NULL;
		}
		char *next = g_build_filename(name, suffix, NULL);
		g_free(suffix);
		suffix = next;
		next = g_path_get_dirname(parent);
		g_free(parent);
		parent = next;
	}

	g_autofree char *resolved = g_canonicalize_filename(suffix, base);
	size_t len = strlen(input);
	if (!strcmp(input, "/") || (g_str_has_prefix(resolved, input) &&
	    (resolved[len] == '/' || resolved[len] == '\0'))) {
		fprintf(stderr, "Destination must be outside the input tree: %s\n", path);
		return NULL;
	}
	return g_steal_pointer(&resolved);
}

bool prepare_output(const char *path, uint64_t total, bool skip_check)
{
	if (g_mkdir_with_parents(path, 0750) != 0) {
		perror(path);
		return false;
	}
	DIR *dir = opendir(path);
	if (!dir) {
		perror(path);
		return false;
	}
	struct dirent *entry;
	errno = 0;
	while ((entry = readdir(dir))) {
		if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, ".."))
			break;
	}
	bool empty = entry == NULL;
	int error = errno;
	if (closedir(dir) != 0 || error) {
		if (error)
			errno = error;
		perror(path);
		return false;
	}
	if (!empty) {
		fprintf(stderr, "Output directory must be empty: %s\n", path);
		return false;
	}

	if (!skip_check) {
		struct statvfs fs;
		if (statvfs(path, &fs) != 0) {
			perror(path);
			return false;
		}
		/* Compare blocks, rounding up without overflowing a byte product. */
		uint64_t unit = fs.f_frsize ? fs.f_frsize : fs.f_bsize;
		if (!unit || total / unit + (total % unit != 0) > fs.f_bavail) {
			fprintf(stderr, "Not enough free space in %s\n", path);
			return false;
		}
	}
	return true;
}

/* Only a real calendar date can supply directory components. */
static bool valid_date(const char *date)
{
	if (!date || strlen(date) < 10 || date[4] != ':' || date[7] != ':' ||
	    (date[10] && date[10] != ' '))
		return false;
	for (int i = 0; i < 10; i++)
		if (i != 4 && i != 7 && !g_ascii_isdigit(date[i]))
			return false;
	GDateDay day = (GDateDay)strtoul(date + 8, NULL, 10);
	GDateMonth month = (GDateMonth)strtoul(date + 5, NULL, 10);
	GDateYear year = (GDateYear)strtoul(date, NULL, 10);
	return g_date_valid_dmy(day, month, year);
}

char *dated_path(const char *source, const char *relative, unsigned levels)
{
	if (!levels)
		return g_strdup(relative);

	g_autoptr(GExiv2Metadata) metadata = gexiv2_metadata_new();
	g_autofree char *date = NULL;
	if (gexiv2_metadata_open_path(metadata, source, NULL))
		date = gexiv2_metadata_try_get_tag_string(metadata, "Exif.Image.DateTime", NULL);
	if (!valid_date(date))
		return g_build_filename("NONE", relative, NULL);

	date[4] = date[7] = '/';
	date[4 + 3 * (levels - 1)] = '\0';
	return g_build_filename(date, relative, NULL);
}
