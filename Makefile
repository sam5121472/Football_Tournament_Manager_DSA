football: football.c
	$(CC) -std=c99 -Wall -Wextra -o football football.c

clean:
	rm -f football
