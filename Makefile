CC = gcc
CFLAGS = -O3 -march=native -std=c11 -Wall -Wextra
LDFLAGS = -fopenmp -lm

TARGET = prime-search
SOURCE = main.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -fopenmp -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(TARGET)
