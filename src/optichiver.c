#include "optichiver.h"

#include <errno.h>
#include <getopt.h>
#include <gexiv2/gexiv2.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

static void usage(void)
{
	puts("Usage: optichiver --input DIR --output DIR [options]\n"
	     "       optichiver --input DIR --hash --hashfile FILE [--checksum NAME]\n"
	     "  -i, --input DIR      Tree of regular files to archive\n"
	     "  -o, --output DIR     New or empty destination directory\n"
	     "  -b, --size SIZE      DVD (default), DVD-DL, BD, BD-DL, BD-QL\n"
	     "  -k, --custom         Allow a positive byte count for --size\n"
	     "  -d, --label PREFIX   Disc directory prefix (default disc)\n"
	     "  -f, --format FORMAT  Prefix relative paths with Y, YM, YMD or NONE (default)\n"
	     "  -j, --hash           Write hashes.txt on each disc\n"
	     "  -e, --checksum NAME  sha256 (default), sha224, sha384, sha512, md5, sha1,\n"
	     "                       ripemd160, blake2b512 or blake2s256\n"
	     "  -g, --hashfile FILE  Also write input hashes to a new file\n"
	     "  -a, --skipcheck      Skip the output free space estimate\n"
	     "  -v, --verbose        Show file assignments\n"
	     "  -h, --help           Show this help");
}

static uint64_t capacity(const char *value, bool custom)
{
	static const struct {
		const char *name;
		uint64_t bytes;
	} sizes[] = {
		{"DVD", 4700000000}, {"DVD-DL", 9400000000}, {"BD", 25000000000},
		{"BD-DL", 50000000000}, {"BD-QL", 100000000000},
	};

	for (size_t i = 0; i < G_N_ELEMENTS(sizes); i++)
		if (strcmp(value, sizes[i].name) == 0)
			return sizes[i].bytes;

	if (!custom || !g_ascii_isdigit(*value))
		return 0;
	char *end;
	errno = 0;
	uintmax_t bytes = strtoumax(value, &end, 10);
	return errno || *end || bytes > UINT64_MAX ? 0 : (uint64_t)bytes;
}

static const EVP_MD *checksum_algorithm(const char *name)
{
	static const char *const names[] = {
		"md5", "sha1", "ripemd160", "blake2b512", "blake2s256",
		"sha224", "sha256", "sha384", "sha512",
	};
	for (size_t i = 0; i < G_N_ELEMENTS(names); i++)
		if (strcmp(name, names[i]) == 0)
			return EVP_get_digestbyname(name);
	return NULL;
}

static bool parse_options(int argc, char **argv, Options *options)
{
	static const struct option flags[] = {
		{"input", required_argument, NULL, 'i'},
		{"output", required_argument, NULL, 'o'},
		{"size", required_argument, NULL, 'b'},
		{"custom", no_argument, NULL, 'k'},
		{"format", required_argument, NULL, 'f'},
		{"label", required_argument, NULL, 'd'},
		{"hash", no_argument, NULL, 'j'},
		{"checksum", required_argument, NULL, 'e'},
		{"hashfile", required_argument, NULL, 'g'},
		{"skipcheck", no_argument, NULL, 'a'},
		{"verbose", no_argument, NULL, 'v'},
		{"help", no_argument, NULL, 'h'},
		{0}
	};
	bool custom = false, hash = false;
	const char *size = "DVD", *format = "NONE";
	options->label = "disc";

	int option;
	while ((option = getopt_long(argc, argv, "hi:o:b:kf:d:je:g:av", flags, NULL)) != -1) {
		switch (option) {
		case 'i': options->input = optarg; break;
		case 'o': options->output = optarg; break;
		case 'b': size = optarg; break;
		case 'k': custom = true; break;
		case 'f': format = optarg; break;
		case 'd': options->label = optarg; break;
		case 'j': hash = true; break;
		case 'e': options->checksum = optarg; break;
		case 'g': options->hashfile = optarg; break;
		case 'a': options->skip_check = true; break;
		case 'v': options->verbose = true; break;
		case 'h': usage(); exit(EXIT_SUCCESS);
		default: return false;
		}
	}
	if (optind != argc || !options->input || !*options->input ||
	    (!options->output && !options->hashfile) ||
	    (options->output && !*options->output) ||
	    (options->hashfile && !*options->hashfile)) {
		fprintf(stderr, "Expected --input and --output or --hashfile. See --help.\n");
		return false;
	}
	if (!*options->label || strchr(options->label, '/')) {
		fprintf(stderr, "Disc label must be a nonempty filename prefix.\n");
		return false;
	}
	options->capacity = capacity(size, custom);
	if (!options->capacity) {
		fprintf(stderr, "Invalid disc size '%s'. Use --custom for bytes.\n", size);
		return false;
	}
	if (!strcmp(format, "Y") || !strcmp(format, "YM") || !strcmp(format, "YMD"))
		options->date_levels = (unsigned)strlen(format);
	else if (strcmp(format, "NONE")) {
		fprintf(stderr, "Unknown date format '%s'.\n", format);
		return false;
	}
	if (!hash && (options->checksum || options->hashfile)) {
		fprintf(stderr, "--checksum and --hashfile require --hash.\n");
		return false;
	}
	if (hash) {
		if (!options->checksum)
			options->checksum = "sha256";
		options->digest = checksum_algorithm(options->checksum);
		if (!options->digest) {
			fprintf(stderr, "Unknown or unavailable checksum '%s'.\n", options->checksum);
			return false;
		}
	}
	return true;
}

int main(int argc, char **argv)
{
	Options options = {0};
	if (!parse_options(argc, argv, &options))
		return EXIT_FAILURE;
	if (options.date_levels && !gexiv2_initialize()) {
		fprintf(stderr, "Could not initialize GExiv2.\n");
		return EXIT_FAILURE;
	}

	gint64 start = g_get_monotonic_time();
	if (!archive(&options))
		return EXIT_FAILURE;
	printf("Optichiver complete in %.3f seconds\n",
	       (double)(g_get_monotonic_time() - start) / G_USEC_PER_SEC);
	return EXIT_SUCCESS;
}
