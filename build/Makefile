CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -O2
SRC = ../src/main.c
OUT = slender

ifeq ($(OS),Windows_NT)
    OUT = slender.exe
    LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
else ifeq ($(shell uname),Darwin)
    LIBS = -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreVideo
else
    LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

all: $(OUT)

$(OUT): $(wildcard ../src/*.h) $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(OUT) $(LIBS)

run: all
	./$(OUT)

clean:
	rm -f slender slender.exe

.PHONY: all run clean
