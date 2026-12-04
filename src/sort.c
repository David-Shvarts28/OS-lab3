#define _GNU_SOURCE

#include "sort.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MIN_PARALLEL 10000

typedef struct {
    int *a;
    int left;
    int right;
} range_t;

static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static int max_threads;
static int active;
static int created_count;
static int peak_count;
static int print_threads;

static void lock(void) {
    int rc = pthread_mutex_lock(&mutex);
    if (rc != 0) {
        fprintf(stderr, "pthread_mutex_lock: %s\n", strerror(rc));
        exit(1);
    }
}

static void unlock(void) {
    int rc = pthread_mutex_unlock(&mutex);
    if (rc != 0) {
        fprintf(stderr, "pthread_mutex_unlock: %s\n", strerror(rc));
        exit(1);
    }
}


static int take_thread(void) {
    int ok = 0;
    lock();
    if (active < max_threads) {
        active++;
        created_count++;
        if (active > peak_count) {
            peak_count = active;
        }
        ok = 1;
    }
    unlock();
    return ok;
}

static void release_thread(void) {
    lock();
    active--;
    unlock();
}

static void quick_sort(int *a, int left, int right);

static void *sort_thread(void *p) {
    range_t *r = p;
    if (print_threads) {
        printf("[поток tid=%d] сортирую [%d, %d], элементов: %d\n",
               gettid(), r->left, r->right, r->right - r->left + 1);
    }
    quick_sort(r->a, r->left, r->right);
    release_thread();
    return NULL;
}

static void quick_sort(int *a, int left, int right) {
    if (left >= right) {
        return;
    }


    int x = a[left], y = a[left + (right - left) / 2], z = a[right];
    int pivot;
    if ((x <= y && y <= z) || (z <= y && y <= x)) {
        pivot = y;
    } else if ((y <= x && x <= z) || (z <= x && x <= y)) {
        pivot = x;
    } else {
        pivot = z;
    }


    int i = left, j = right;
    while (i <= j) {
        while (a[i] < pivot) {
            i++;
        }
        while (a[j] > pivot) {
            j--;
        }
        if (i <= j) {
            int tmp = a[i];
            a[i] = a[j];
            a[j] = tmp;
            i++;
            j--;
        }
    }


    pthread_t tid;
    range_t r = {a, left, j};
    int spawned = 0;

    if (j - left + 1 >= MIN_PARALLEL && take_thread()) {
        int rc = pthread_create(&tid, NULL, sort_thread, &r);
        if (rc == 0) {
            spawned = 1;
        } else {
            fprintf(stderr, "pthread_create: %s, сортирую в текущем потоке\n", strerror(rc));
            lock();
            active--;
            created_count--;
            unlock();
        }
    }

    if (!spawned) {
        quick_sort(a, left, j);
    }
    quick_sort(a, i, right);


    if (spawned) {
        int rc = pthread_join(tid, NULL);
        if (rc != 0) {
            fprintf(stderr, "pthread_join: %s\n", strerror(rc));
            exit(1);
        }
    }
}

void parallel_quick_sort(int *a, int n, int max, int verbose, int *created, int *peak) {
    max_threads = max;
    active = 1;
    created_count = 0;
    peak_count = 1;
    print_threads = verbose;

    quick_sort(a, 0, n - 1);

    *created = created_count;
    *peak = peak_count;
}
