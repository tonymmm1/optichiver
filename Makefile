EXEC = optichiver
HFILES = $(SOURCE_DIR)/optichiver.h
INCLUDE_DIR = include
SOURCE = $(EXEC).c
SOURCE_DIR = src
TESTS_DIR = tests

CFLAGS = -std=gnu89 -Wall -Wextra -fpic -I$(INCLUDE_DIR) 
LDFLAGS:=$(shell dpkg-buildflags --get LDFLAGS)

ifdef DEBUG
	CFLAGS += -O0 -g
else
	CFLAGS += -O2 -DNDEBUG
endif

all: $(EXEC)

$(EXEC): $(SOURCE_DIR)/$(SOURCES) $(HFILES) 
	$(CC) $(CFLAGS) $(LDFLAGS) -o $(EXEC) $(SOURCE_DIR)/$(SOURCE) $(HFILES) -lcrypto

test: $(TESTS_DIR)/test.c $(HFILES)
	make $(EXEC)
	$(CC) $(CFLAGS) $(LDFLAGS) -o tests/test $(TESTS_DIR)/test.c $(HFILES) -lcrypto  
	cd tests
	./tests/test

clean: 
	rm -rf $(EXEC) $(SOURCE_DIR)/*.o tests/*.o tests/test tests/tmp
