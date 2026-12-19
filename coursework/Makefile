all: scheduler

scheduler: dag_sheduler.c
	gcc -Wall -Wextra -Wpedantic -std=c11 dag_sheduler.c -o scheduler

run: scheduler
	./scheduler config.ini

clean:
	rm -f scheduler