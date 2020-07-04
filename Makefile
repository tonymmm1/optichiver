LIB = libtoml.a 
LIB_SHARED = libtoml.so 
SOURCE_DIR = src
SOURCE = $(EXEC).c
EXEC = optichiver
INCLUDE_DIR = include

CFLAGS = -std=c89 -Wall -Wextra -fpic -I$(INCLUDE_DIR)
LDFLAGS:=$(shell dpkg-buildflags --get LDFLAGS)

ifdef DEBUG
	CFLAGS += -O0 -g
else
	CFLAGS += -O2 -DNDEBUG
endif

all: $(EXEC) $(LIB) $(LIB_SHARED)

libtoml.a: $(SOURCE_DIR)/toml.o
	ar -rcs $@ $^

libtoml.so: $(SOURCE_DIR)/toml.o
	$(CC) -shared -o $@ $^

$(EXEC): $(SOURCE_DIR)/$(SOURCES) $(LIB)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $(EXEC) $(SOURCE_DIR)/$(SOURCE) $(LIB)

prefix ?= /usr/local

install: all
	install -d ${prefix}/include ${prefix}/lib
	install $(INCLUDE_DIR)/$(DEPS) ${prefix}/include
	install $(LIB) ${prefix}/lib
	install $(LIB_SHARED) ${prefix}/lib

clean: 
	rm -f $(EXEC) $(SOURCE_DIR)/*.o $(LIB) $(LIB_SHARED)
