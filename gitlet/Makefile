# C-Gitlet 构建文件
# Windows + MinGW / Linux + gcc 通用

CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -O2
TARGET   = gitlet
OBJS     = gitlet_main.o gitlet.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

gitlet_main.o: gitlet_main.c gitlet.h
	$(CC) $(CFLAGS) -c gitlet_main.c

gitlet.o: gitlet.c gitlet.h
	$(CC) $(CFLAGS) -c gitlet.c

clean:
	rm -f $(OBJS) $(TARGET) $(TARGET).exe

.PHONY: all clean
