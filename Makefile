# CSCE 492 - Remote Shell
# Makefile for building server and client executables
#
# Usage: make          - Build both server and client
#        make server   - Build server only
#        make client   - Build client only
#        make clean    - Remove built executables

CC = gcc
CFLAGS = -Wall -Wextra -g
TARGETS = server client

.PHONY: all clean

all: $(TARGETS)

server: server.c
	$(CC) $(CFLAGS) -o server server.c

client: client.c
	$(CC) $(CFLAGS) -o client client.c

clean:
	rm -f $(TARGETS)
