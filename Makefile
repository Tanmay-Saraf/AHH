CC = gcc
CFLAGS = -Wall -Werror -Wextra -std=c17 -pedantic -Iinclude ${shell pkg-config --cflags sdl3}
LIBS = ${shell pkg-config --libs sdl3} -lm
TARGET = ahh

all : ${TARGET}

${TARGET} : ahh.o
			${CC} ${CFLAGS} -o ${TARGET} ahh.o ${LIBS}

ahh.o : ahh.c
		${CC} ${CFLAGS} -c ahh.c
clean : 
		rm -f ahh.o ${TARGET}
.PHONY : all clean