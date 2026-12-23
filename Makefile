CC = gcc
CFLAGS = -Iglad
LIBS = -lglfw -lGL -lm
COMMON = glad/glad.c
all:main
%: %.c $(COMMON)
	$(CC) $< $(COMMON) $(CFLAGS) $(LIBS) -o $@
