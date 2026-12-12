#include "optichiver.h"

#include <string.h>
#include <unistd.h>

bool manifest_open(Manifest *manifest, const char *path, const char *checksum)
{
	FILE *stream = fopen(path, "wx");
	if (!stream) {
		perror(path);
		return false;
	}
	manifest->path = g_strdup(path);
	manifest->stream = stream;

	g_autoptr(GDateTime) now = g_date_time_new_now_local();
	g_autofree char *date = g_date_time_format(now, "%Y-%m-%d_%H:%M:%S");
	if (fprintf(stream, "[Optichiver]\n  host: %s\n  date: %s\n"
	            "  checksum: %s\n[hashes]\n", g_get_host_name(), date, checksum) < 0) {
		perror(path);
		return false;
	}
	return true;
}

bool manifest_add(Manifest *manifest, const char *hex, const char *name)
{
	if (!manifest->stream)
		return true;

	/* Match the GNU checksum tools' escaping for unusual filenames. */
	FILE *stream = manifest->stream;
	if (strpbrk(name, "\\\n\r")) {
		fprintf(stream, "\\%s  ", hex);
		for (; *name; name++) {
			switch (*name) {
			case '\\': fputs("\\\\", stream); break;
			case '\n': fputs("\\n", stream); break;
			case '\r': fputs("\\r", stream); break;
			default: fputc(*name, stream);
			}
		}
		fputc('\n', stream);
	} else {
		fprintf(stream, "%s  %s\n", hex, name);
	}
	if (ferror(stream)) {
		perror(manifest->path);
		return false;
	}
	return true;
}

bool manifest_close(Manifest *manifest, bool complete)
{
	if (!manifest->stream)
		return complete;
	if (fclose(manifest->stream) != 0) {
		perror(manifest->path);
		complete = false;
	}
	if (!complete && unlink(manifest->path) != 0)
		perror(manifest->path);
	g_free(manifest->path);
	*manifest = (Manifest){0};
	return complete;
}
