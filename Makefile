CC = gcc
CFLAGS = -Wall -Werror -Wextra -std=c17 -pedantic 
TARGET = ahh

all : ${TARGET}

${TARGET} : ahh.o
			${CC} ${CFLAGS} -o ${TARGET} ahh.o

ahh.o : ahh.c
		${CC} ${CFLAGS} -c ahh.c
clean : 
		rm -f ahh.o ${TARGET}
.PHONY : all clean