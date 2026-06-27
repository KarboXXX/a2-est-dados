CC = gcc
CFLAGS = -Wall -Wextra -O3
TARGET1 = avl
TARGET2 = hash

SRC = $(wildcard *.c)
OBJ1 = avl.o
OBJ2 = hash.o

all: $(TARGET1) $(TARGET2)
$(TARGET1): $(OBJ1)
	$(CC) $(CFLAGS) -o $(TARGET1) $(OBJ1)

$(TARGET2): $(OBJ2)
	$(CC) $(CFLAGS) -o $(TARGET2) $(OBJ2)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ1) $(OBJ2) $(TARGET1) $(TARGET2)

.PHONY: all clean run