CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -Wshadow -O0 -g

all: bin/main bin/kasa bin/maszynista bin/pasazer bin/zawiadowca bin/generator

bin/main: src/main.c src/common.c src/common.h src/ipc.c src/ipc.h src/config.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

bin/kasa: src/kasa.c src/common.c src/common.h src/ipc.c src/ipc.h src/config.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

bin/maszynista: src/maszynista.c src/common.c src/common.h src/ipc.c src/ipc.h src/config.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

bin/pasazer: src/pasazer.c src/common.c src/common.h src/ipc.c src/ipc.h src/config.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

bin/zawiadowca: src/zawiadowca.c src/common.c src/common.h src/ipc.c src/ipc.h src/config.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@

bin/generator: src/generator.c src/common.c src/common.h src/ipc.c src/ipc.h src/config.h
	@mkdir -p bin
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@


clean:
	rm -rf bin

.PHONY: all clean