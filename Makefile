CC = gcc
CFLAGS = -Wall -Wshadow -Wvla -g -I.
LDFLAGS = -pthread

all: cyclictest_mutex cyclictest_sem

cyclictest_sem: cyclictest_sem.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o cyclictest_sem cyclictest_sem.o

cyclictest_sem.o: cyclictest_sem.c
	$(CC) $(CFLAGS) -c cyclictest_sem.c

cyclictest_mutex: cyclictest_mutex.o
	$(CC) $(CFLAGS) $(LDFLAGS) -o cyclictest_mutex cyclictest_mutex.o

cyclictest_mutex.o: cyclictest_mutex.c
	$(CC) $(CFLAGS) -c cyclictest_mutex.c

debug:
	$(CC) $(CFLAGS) -DDEBUG -c cyclictest_sem.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o cyclictest_sem cyclictest_sem.o
	$(CC) $(CFLAGS) -DDEBUG -c cyclictest_mutex.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o cyclictest_mutex cyclictest_mutex.o

clean:
	rm -f cyclictest_mutex cyclictest_sem *.o
