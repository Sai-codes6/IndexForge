# ─────────────────────────────────────────────────────────────────────────────
# Author : sai
# Date   : 13/10/25
# File   : Makefile
#
# Project: InvertedSearch — Multi-Document Text Indexing & Query Retrieval Engine
#
# Targets:
#   all       Build the inverted_search binary (default)
#   clean     Remove all generated objects and the binary
#   rebuild   clean + all in one step
# ─────────────────────────────────────────────────────────────────────────────

CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -g
TARGET  = inverted_search

SRCS    = main.c              \
          inverted_index.c    \
          file_validation.c   \
          insert_last.c       \
          create_database.c   \
          display_database.c  \
          search.c            \
          update_database.c   \
          save_database.c

OBJS    = $(SRCS:.c=.o)
HEADER  = inverted_index.h

.PHONY: all clean rebuild

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^
	@echo "Build complete: ./$(TARGET)"

# Every object file depends on the shared header so a header change
# triggers a full rebuild automatically.
%.o: %.c $(HEADER)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)
	@echo "Cleaned."

rebuild: clean all
