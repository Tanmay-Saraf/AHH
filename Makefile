CC = gcc
CFLAGS = -Wall -Werror -Wextra -fsanitize=address -g -std=c17 -pedantic -Iinclude ${shell pkg-config --cflags sdl3}
LIBS = ${shell pkg-config --libs sdl3} -lm
TARGET = ahh
SRCS = ${wildcard src/*.c}
OBJS = ${SRCS:src/%.c=%.o}

all : ${TARGET}

${TARGET} : ${OBJS}
			${CC} ${CFLAGS} -o ${TARGET} ${OBJS} ${LIBS}

%.o : src/%.c
		${CC} ${CFLAGS} -c $< -o $@ 

clean : 
		rm -f *.o ${TARGET}
.PHONY : all clean