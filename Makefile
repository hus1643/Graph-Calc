CC = gcc
CFLAGS = -Iglad
LIBS = -lglfw -lGL
COMMON = glad/glad.c

%: %.c $(COMMON)
	$(CC) $< $(COMMON) $(CFLAGS) $(LIBS) -o $@
