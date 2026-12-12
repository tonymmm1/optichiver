#define _GNU_SOURCE
#include "optichiver.h"

#include <errno.h>
#include <fcntl.h>
#include <openssl/err.h>
#include <unistd.h>

static bool matches_scan(int fd, const char *source, const SourceFile *file)
{
	struct stat st;
	if (fstat(fd, &st) != 0) {
		perror(source);
		return false;
	}
	if (!S_ISREG(st.st_mode) || file->device != st.st_dev || file->inode != st.st_ino ||
	    file->size != (uint64_t)st.st_size || file->modified.tv_sec != st.st_mtim.tv_sec ||
	    file->modified.tv_nsec != st.st_mtim.tv_nsec) {
		fprintf(stderr, "Input changed during archiving: %s\n", source);
		return false;
	}
	return true;
}

static bool write_all(int fd, const unsigned char *data, size_t length)
{
	while (length) {
		ssize_t written = write(fd, data, length);
		if (written < 0 && errno == EINTR)
			continue;
		if (written <= 0) {
			if (!written)
				errno = EIO;
			return false;
		}
		data += written;
		length -= (size_t)written;
	}
	return true;
}

static bool stream_file(int in, int out, const SourceFile *file, const char *source,
                        const char *destination, EVP_MD_CTX *hash)
{
	unsigned char buffer[128 * 1024];
	uint64_t remaining = file->size;
#ifdef __linux__
	/* Let the filesystem handle copies without hashing. Both offsets
	 * advance on success, so the buffered loop can finish a partial copy. */
	while (!hash && remaining) {
		ssize_t n = copy_file_range(in, NULL, out, NULL, MIN(remaining, 1U << 30), 0);
		if (n > 0) {
			remaining -= (uint64_t)n;
			continue;
		}
		if (!n || errno == EXDEV || errno == EOPNOTSUPP || errno == ENOSYS ||
		    errno == EINVAL || errno == EPERM)
			break;
		if (errno != EINTR) {
			perror(destination);
			return false;
		}
	}
#endif
	while (remaining) {
		ssize_t n = read(in, buffer, MIN(remaining, sizeof(buffer)));
		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0) {
			perror(source);
			return false;
		}
		if (!n) {
			fprintf(stderr, "Unexpected end of input: %s\n", source);
			return false;
		}
		size_t count = (size_t)n;
		if (out >= 0 && !write_all(out, buffer, count)) {
			perror(destination);
			return false;
		}
		if (hash && EVP_DigestUpdate(hash, buffer, count) != 1) {
			ERR_print_errors_fp(stderr);
			return false;
		}
		remaining -= count;
	}
	return matches_scan(in, source, file);
}

/* A NULL destination requests just the input checksum. */
bool copy_file(const SourceFile *file, const char *source, const char *destination,
               const EVP_MD *digest, char *hex)
{
	int in = open(source, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
	if (in < 0) {
		perror(source);
		return false;
	}
	int out = -1;
	EVP_MD_CTX *hash = NULL;
	bool ok = false;
	if (!matches_scan(in, source, file))
		goto done;
	if (digest) {
		hash = EVP_MD_CTX_new();
		if (!hash || EVP_DigestInit_ex(hash, digest, NULL) != 1) {
			ERR_print_errors_fp(stderr);
			goto done;
		}
	}
	if (destination) {
		out = open(destination, O_CREAT | O_EXCL | O_WRONLY, 0640);
		if (out < 0) {
			perror(destination);
			goto done;
		}
	}
	if (!stream_file(in, out, file, source, destination, hash))
		goto done;

	if (hash) {
		static const char digits[] = "0123456789abcdef";
		unsigned char bytes[EVP_MAX_MD_SIZE];
		unsigned int length;
		if (EVP_DigestFinal_ex(hash, bytes, &length) != 1) {
			ERR_print_errors_fp(stderr);
			goto done;
		}
		for (unsigned int i = 0; i < length; i++) {
			hex[2 * i] = digits[bytes[i] >> 4];
			hex[2 * i + 1] = digits[bytes[i] & 15];
		}
		hex[2 * length] = '\0';
	}
	ok = true;

done:
	EVP_MD_CTX_free(hash);
	if (close(in) != 0) {
		perror(source);
		ok = false;
	}
	if (out >= 0) {
		if (close(out) != 0) {
			perror(destination);
			ok = false;
		}
		if (!ok && unlink(destination) != 0)
			perror(destination);
	}
	return ok;
}
