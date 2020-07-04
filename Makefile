EXEC = optichiver
HFILES = $(INCLUDE_DIR)/toml.h $(INCLUDE_DIR)/jhead.h
INCLUDE_DIR = include
SOURCE = $(EXEC).c
SOURCE_DIR = src

CFLAGS = -std=c89 -Wall -Wextra -fpic -I$(INCLUDE_DIR)
LDFLAGS:=$(shell dpkg-buildflags --get LDFLAGS)

ifdef DEBUG
	CFLAGS += -O0 -g
else
	CFLAGS += -O2 -DNDEBUG
endif

all: $(EXEC)

$(EXEC): $(SOURCE_DIR)/$(SOURCES) $(HFILES)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $(EXEC) $(SOURCE_DIR)/$(SOURCE) $(HFILES)

clean: 
	 rm -f $(EXEC) $(SOURCE_DIR)/*.o 
