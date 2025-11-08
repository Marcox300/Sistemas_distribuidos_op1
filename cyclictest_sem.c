#define _GNU_SOURCE
#include <stdlib.h>
#include <stdio.h>
#include <err.h>
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <fcntl.h>
#include <semaphore.h>

#ifdef DEBUG
    #define DEBUG_PRINTF(...) printf("DEBUG: "__VA_ARGS__)
#else
    #define DEBUG_PRINTF(...)
#endif

#define TIME_MICRO 1000 // minimum time in each measurement
#define TOTAL_TIME_MIN 1 // measurement time in minutes
typedef struct Result Result;
typedef struct Results Results;
typedef struct Latency_stat Latency_stat;

struct Result {
    pthread_t thread;
    long long *latencies;
    int num_measurements; // number of measurements in that core
    int thread_id;
};

struct Results {
    Result **data;
    int num_cores;
    int num_measurements; // maximum number of measurements
};

struct Latency_stat {
    long long mean;
    long long max;
};

sem_t sem_bin;
int num_threads = 1;

Results *mk_results(int num_cores, int num_measurements) {
    Results *r = (Results *)malloc(sizeof(Results));
    if (!r) {
        errx(EXIT_FAILURE, "Error: can't allocate Results");
    }
    r->num_cores = num_cores;
    r->num_measurements = num_measurements;
    r->data = (Result **)malloc(num_cores * sizeof(Result *));
    if (!r->data) {
        errx(EXIT_FAILURE, "Error: can't allocate rows for Results");
    }

    for (int i = 0; i < num_cores; i++) {
        r->data[i] = (Result *)malloc(sizeof(Result));
        if (!r->data[i]) {
            errx(EXIT_FAILURE, "Error: can't allocate Result");
        }
        r->data[i]->latencies = (long long*)calloc(num_measurements, sizeof(long long));
        if (!r->data[i]->latencies) {
            errx(EXIT_FAILURE, "Error: can't allocate latencies");
        }
        r->data[i]->num_measurements = num_measurements;
        r->data[i]->thread_id = i;
    }
    return r;
}

void free_results(Results *r) {
    if (!r){
        return;
    }

    for (int i = 0; i < r->num_cores; i++) {
        free(r->data[i]->latencies);
        free(r->data[i]);
    }
    free(r->data);
    free(r);
}

void *measuring_thread_func(void *arg) {
    Result *res = (Result*)arg;
    struct timespec start_test_timer, t_start, t_end;
    long long nsec, sec;

    // start measurements
    clock_gettime(CLOCK_MONOTONIC, &start_test_timer);

    for (int i = 0; i < res->num_measurements; i++) {
        usleep(TIME_MICRO);
        clock_gettime(CLOCK_MONOTONIC, &t_start);
        sem_wait(&sem_bin);
        clock_gettime(CLOCK_MONOTONIC, &t_end);
        sem_post(&sem_bin);

        sec = t_end.tv_sec - t_start.tv_sec;
        nsec = t_end.tv_nsec - t_start.tv_nsec;
        if (nsec < 0) {
            sec -= 1;
            nsec += 1000000000LL;
        }
        res->latencies[i] = sec * 1000000000LL + nsec;


        sec = t_end.tv_sec - start_test_timer.tv_sec;
        nsec = t_end.tv_nsec - start_test_timer.tv_nsec;
        if (nsec < 0) {
            sec -= 1;
            nsec += 1000000000LL;
        }
        
        if (sec * 1000000000LL + nsec >= TOTAL_TIME_MIN * 60 * 1000000000LL) {
            res->num_measurements = i + 1;
            break;
        }
    }
    return NULL;
}

Latency_stat calculate_local_mean_and_max(Result *res) {
    Latency_stat stats;
    stats.mean = 0;
    stats.max = 0;

    long long sum = 0;
    long long max = res->latencies[0];

    for (int i = 0; i < res->num_measurements; i++) {
        long long val = res->latencies[i];
        sum += val;
        if (val > max) {
            max = val;
        }
    }

    stats.mean = sum / res->num_measurements;
    stats.max = max;
    return stats;
}

int main(int argc, char *argv[]) {
    if (argc > 1) {
        num_threads = atoi(argv[1]);
        if (num_threads <= 0) {
            fprintf(stderr, "Error: the number of threads must be greater than 0.\n");
            exit(EXIT_FAILURE);
        }
    }


    int num_measurements = TOTAL_TIME_MIN * 60 * 1000000 / TIME_MICRO;
    DEBUG_PRINTF("Num max of measures %d\n", num_measurements);
    Latency_stat *stats = (Latency_stat *)malloc(num_threads * sizeof(Latency_stat));
    long long total_mean = 0, total_max = 0;
    Results *results = mk_results(num_threads, num_measurements);

    if (sem_init(&sem_bin, 0, 1) != 0) {
        errx(EXIT_FAILURE, "Error initializing binary semaphore");
    }

    DEBUG_PRINTF("We start the measurement\n");

    for (int i = 0; i < num_threads; i++) {
        if (pthread_create(&results->data[i]->thread, NULL, measuring_thread_func, results->data[i]) != 0) {
            free_results(results);
            free(stats);
            errx(EXIT_FAILURE, "Error creating thread for core %d", i);
        }
    }

    for (int i = 0; i < num_threads; i++) {
        pthread_join(results->data[i]->thread, NULL);
    }

    for (int i = 0; i < num_threads; i++) {
        stats[i] = calculate_local_mean_and_max(results->data[i]);
        /*printf("[%d]  latencia media = %09lld ns | max = %09lld ns\n",
               i, stats[i].mean, stats[i].max);*/
    }

    // save data
    char filename[64];
    snprintf(filename, sizeof(filename), "cyclictest_sem_%d.csv", num_threads);

    FILE *f = fopen(filename, "w");
    if (!f) {
        free_results(results);
        free(stats);
        errx(EXIT_FAILURE, "Can't open %s for writing", filename);
    }
    fprintf(f, "NUM,NUMERO_ITERACION,LATENCIA\n");
    for (int i = 0; i < num_threads; i++) {
        for (int j = 0; j < results->data[i]->num_measurements; j++) {
            fprintf(f, "%d,%d,%lld\n", i, j, results->data[i]->latencies[j]);
        }
    }
    fclose(f);

    for (int i = 0; i < num_threads; i++) {
        total_mean += stats[i].mean;
        if (stats[i].max > total_max) {
            total_max = stats[i].max;
        }
    }
    printf("\nTotal latencia media = %09lld ns | max = %09lld ns\n", total_mean / num_threads, total_max);

    sem_destroy(&sem_bin);
    free_results(results);
    free(stats);
    exit(EXIT_SUCCESS);
}