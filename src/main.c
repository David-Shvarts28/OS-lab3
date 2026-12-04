#define _GNU_SOURCE

#include "sort.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static void usage(const char *prog) {
    fprintf(stderr, "использование: %s -t <макс. потоков> -n <размер массива> [-v]\n", prog);
}

static int compare_ints(const void *x, const void *y) {
    int a = *(const int *)x;
    int b = *(const int *)y;
    return (a > b) - (a < b);
}

int main(int argc, char **argv) {
    int max_threads = 0, n = 0, verbose = 0;
    int opt;

    while ((opt = getopt(argc, argv, "t:n:v")) != -1) {
        switch (opt) {
        case 't': max_threads = atoi(optarg); break;
        case 'n': n = atoi(optarg); break;
        case 'v': verbose = 1; break;
        default:
            usage(argv[0]);
            return 1;
        }
    }
    if (max_threads <= 0 || n <= 0) {
        usage(argv[0]);
        return 1;
    }

    printf("[main pid=%d tid=%d] n=%d, макс. потоков=%d\n", getpid(), gettid(), n, max_threads);

    long pages = sysconf(_SC_PHYS_PAGES);
    long page_size = sysconf(_SC_PAGE_SIZE);
    if (pages == -1 || page_size == -1) {
        perror("sysconf");
        return 1;
    }
    double need_mb = 2.0 * n * sizeof(int) / (1024 * 1024);
    double have_mb = (double)pages * page_size / (1024 * 1024);
    if (need_mb > have_mb * 0.8) {
        fprintf(stderr, "не хватит памяти: нужно %.0f МБ, всего %.0f МБ\n", need_mb, have_mb);
        return 1;
    }

    int *a = malloc(n * sizeof(int));
    int *check = malloc(n * sizeof(int));
    if (a == NULL || check == NULL) {
        perror("malloc");
        free(a);
        free(check);
        return 1;
    }

    srand(42);
    for (int i = 0; i < n; i++) {
        a[i] = rand() - RAND_MAX / 2;
    }
    memcpy(check, a, n * sizeof(int));

    struct timespec start, end;
    int created, peak;

    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1) {
        perror("clock_gettime");
        free(a);
        free(check);
        return 1;
    }
    parallel_quick_sort(a, n, max_threads, verbose, &created, &peak);
    if (clock_gettime(CLOCK_MONOTONIC, &end) == -1) {
        perror("clock_gettime");
        free(a);
        free(check);
        return 1;
    }

    double ms = (end.tv_sec - start.tv_sec) * 1000.0 + (end.tv_nsec - start.tv_nsec) / 1e6;
    printf("время сортировки: %.3f мс\n", ms);
    printf("потоков создано: %d, одновременно работало максимум: %d (из %d, вместе с главным)\n",
           created, peak, max_threads);

    qsort(check, n, sizeof(int), compare_ints);
    int ok = memcmp(a, check, n * sizeof(int)) == 0;
    printf("проверка (сравнение с qsort): %s\n", ok ? "OK" : "ОШИБКА");

    printf("первые элементы:");
    for (int i = 0; i < n && i < 5; i++) {
        printf(" %d", a[i]);
    }
    printf("\n");

    free(a);
    free(check);
    return ok ? 0 : 1;
}
