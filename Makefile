CC ?= cc
PKG_CONFIG ?= pkg-config
PYTHON ?= python3
PACKAGES = libcrypto 'glib-2.0 >= 2.58' 'gexiv2 >= 0.14'
SOURCES = src/optichiver.c src/sorter.c src/file_copy.c src/hasher.c src/paths.c
OBJECTS = $(SOURCES:.c=.o)

PACKAGE_FLAGS := $(shell $(PKG_CONFIG) --cflags $(PACKAGES))
CPPFLAGS += -D_XOPEN_SOURCE=700 -D_FILE_OFFSET_BITS=64 $(patsubst -I%,-isystem%,$(PACKAGE_FLAGS))
CFLAGS ?= -O2 -g
ifdef DEBUG
CFLAGS := -O0 -g
endif
WARNINGS = -Wall -Wextra -Wpedantic -Wformat=2 -Wshadow -Wstrict-prototypes -Wconversion
LDLIBS += $(shell $(PKG_CONFIG) --libs $(PACKAGES))

.PHONY: all clean test sanitize
all: optichiver

optichiver: $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

src/%.o: src/%.c src/optichiver.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c17 $(WARNINGS) -c -o $@ $<

test: optichiver
	$(PYTHON) tests/test_optichiver.py

sanitize:
	$(CC) $(CPPFLAGS) -std=c17 $(WARNINGS) -O1 -g -fno-omit-frame-pointer \
		-fsanitize=address,undefined -fno-sanitize-recover=all \
		-o optichiver-sanitize $(SOURCES) $(LDFLAGS) $(LDLIBS)
	OPTICHIVER=./optichiver-sanitize $(PYTHON) tests/test_optichiver.py

clean:
	$(RM) optichiver optichiver-sanitize $(OBJECTS)
