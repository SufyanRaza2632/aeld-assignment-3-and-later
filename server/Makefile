CROSS_COMPILE ?=
CC = ${CROSS_COMPILE}gcc 
CFLAGS = -Wall -Wextra

clean: 
	rm -r *.o aesdsocket

all: aesdsocket.c
	 ${CC} $^  ${CFLAGS} -o $@

default: aesdsocket.c
	${CC} $^ ${CFLAGS} -o $@ 
