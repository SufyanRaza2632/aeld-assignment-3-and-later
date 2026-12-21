CROSS_COMPILE ?=
CC = ${CROSS_COMPILE}gcc 
CFLAGS = -Wall -Wextra

all: aesdsocket
	
aesdsocket:aesdsocket.c
	${CC}   ${CFLAGS} -o $@ $^ 

default: aesdsocket.c
	${CC}  ${CFLAGS} -o $@ $^ 
	
	
clean: 
	rm -f *.o aesdsocket

