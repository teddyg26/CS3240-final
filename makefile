CC = gcc
CFLAGS = -g -std=gnu11 -Werror -Wall -lpthread
OBJ = search.o

all: search

defrag: $(OBJ)
	$(CC) $(CFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $<

test: search
	./search ./tests/small_accounts.bin < ./tests/small_input.txt

vgdb: 
	@if [ -z "$(PROG)" ]; then \
		echo "Usage: make vgdb PROG=search"; exit 1; \
	fi
	valgrind --vgdb=yes --vgdb-error=0 --leak-check=full -s ./$(PROG)

memcheck: 
	@if [ -z "$(PROG)" ]; then \
		echo "Usage: make memcheck PROG=\"search \[input.bin\]\""; exit 1; \
	fi
	valgrind --error-exitcode=1 --leak-check=full --track-origins=yes ./$(PROG)

memsearch: search
	$(MAKE) memcheck PROG="search ./tests/small_accounts.bin < ./tests/small_input.txt"


.PHONY: clean
clean:
	rm -f *.o search