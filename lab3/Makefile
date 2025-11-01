CC = gcc
CFLAGS = -Wall -Wextra -std=c99
LDFLAGS = -lrt -lpthread

all: server client

server: server.c
	$(CC) $(CFLAGS) server.c -o server $(LDFLAGS)

client: client.c
	$(CC) $(CFLAGS) client.c -o client $(LDFLAGS)

clean:
	rm -f server client test.txt

test-data:
	echo "1.5 2.5 3.5" > test.txt
	echo "0.5 1.5" >> test.txt
	@echo "Test file 'test.txt' created"

test: all test-data
	@echo "=== Running test ==="
	@echo "test.txt" | ./server

.PHONY: all clean test-data test