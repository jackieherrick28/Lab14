CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -pedantic

all: Server Client

Server: Server.c
	$(CC) $(CFLAGS) Server.c -o Server

Client: Client.c
	$(CC) $(CFLAGS) Client.c -o Client

clean:
	rm -f Server Client transactions.log

.PHONY: all clean
