CC      = gcc
CFLAGS  = -Wall -Wextra -Werror -g -std=c11
TARGET  = detective
SRCS    = detective.c test_harness.c

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SRCS) detective.h
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

test: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
