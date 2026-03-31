CC = gcc
CFLAGS = -std=c23 -O2 -Wall -Wextra -I.
SRCS = main.c convertfile.c 
TARGET = ConvertFile

all: $(TARGET)


$(TARGET): $(SRCS)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRCS)

# build an executable named 'main' that links main.c with helper modules
main: main.c convertfile.c 
	$(CC) $(CFLAGS) -o main main.c convertfile.c renderer.c

example: example_user.c convertfile.c
	$(CC) $(CFLAGS) -o example_user example_user.c convertfile.c

tb_example: tb_example.c
	# Build header-only termbox in this TU; define feature macros for portability
	$(CC) $(CFLAGS) -DTB_IMPL -D_GNU_SOURCE -D_XOPEN_SOURCE=700 -D_DEFAULT_SOURCE -o tb_example tb_example.c

tb_player: tb_player.c convertfile.c
	$(CC) $(CFLAGS) -DTB_IMPL -D_GNU_SOURCE -D_XOPEN_SOURCE=700 -D_DEFAULT_SOURCE -o tb_player tb_player.c convertfile.c

clean:
	rm -f $(TARGET) example_user *.o

.PHONY: all example clean
