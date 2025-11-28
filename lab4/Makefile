CC = gcc
CFLAGS = -Wall -Wextra -std=c99
LDFLAGS_DL = -ldl

MAIN1_SRC = main1.c
MAIN2_SRC = main2.c
FUNC1_SRC = functions1.c
FUNC2_SRC = functions2.c

TARGET1 = main1
TARGET2 = main2

LIB1_NAME = libfunc1.so
LIB2_NAME = libfunc2.so

all: $(TARGET1) $(TARGET2) $(LIB1_NAME) $(LIB2_NAME)

$(LIB1_NAME): $(FUNC1_SRC) functions.h
	$(CC) $(CFLAGS) -fPIC -c $(FUNC1_SRC) -o $(FUNC1_SRC:.c=.o)
	$(CC) -shared $(FUNC1_SRC:.c=.o) -o $@

$(LIB2_NAME): $(FUNC2_SRC) functions.h
	$(CC) $(CFLAGS) -fPIC -c $(FUNC2_SRC) -o $(FUNC2_SRC:.c=.o)
	$(CC) -shared $(FUNC2_SRC:.c=.o) -o $@

$(TARGET1): $(MAIN1_SRC) $(FUNC1_SRC) functions.h
	$(CC) $(CFLAGS) -c $(FUNC1_SRC) -o $(FUNC1_SRC:.c=.o)
	$(CC) $(CFLAGS) $(MAIN1_SRC) $(FUNC1_SRC:.c=.o) -o $@

$(TARGET2): $(MAIN2_SRC) functions.h
	$(CC) $(CFLAGS) $(MAIN2_SRC) $(LDFLAGS_DL) -o $@

clean:
	$(RM) $(TARGET1) $(TARGET2) $(LIB1_NAME) $(LIB2_NAME) \
	      $(FUNC1_SRC:.c=.o) $(FUNC2_SRC:.c=.o) \
	      $(MAIN1_SRC:.c=.o) $(MAIN2_SRC:.c=.o)

.PHONY: all clean