#include <stdint.h>
#include <stdbool.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <stdarg.h>

typedef struct {
    double x, y, z;
} Point3D;

typedef struct {
    size_t thread_id;
    size_t n_threads;
    Point3D *points;
    size_t n_points;
    double max_area;
    Point3D best_points[3];
    pthread_mutex_t *mutex;
    double *global_max_area;
    Point3D *global_best_points;
    size_t *completed_threads;
} ThreadArgs;

static double distance(const Point3D *a, const Point3D *b) {
    double dx = a->x - b->x;
    double dy = a->y - b->y;
    double dz = a->z - b->z;
    return sqrt(dx*dx + dy*dy + dz*dz);
}

static double triangle_area(const Point3D *a, const Point3D *b, const Point3D *c) {
    double ab = distance(a, b);
    double ac = distance(a, c);
    double bc = distance(b, c);
    
    double s = (ab + ac + bc) / 2.0;
    return sqrt(s * (s - ab) * (s - ac) * (s - bc));
}

static void write_message(const char *message) {
    size_t len = strlen(message);
    ssize_t result = write(STDOUT_FILENO, message, len);
    (void)result; 
}

static void write_error(const char *message) {
    size_t len = strlen(message);
    ssize_t result = write(STDERR_FILENO, message, len);
    (void)result; 
}

static void write_formatted(const char *format, ...) {
    char buffer[256];
    va_list args;
    va_start(args, format);
    int len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    if (len > 0 && len < (int)sizeof(buffer)) {
        ssize_t result = write(STDOUT_FILENO, buffer, len);
        (void)result;
    }
}

static void *find_max_triangle_worker(void *_args) {
    ThreadArgs *args = (ThreadArgs *)_args;
    
    args->max_area = -1.0;
    
    write_formatted("Thread %zu started working...\n", args->thread_id);
    
    for (size_t i = args->thread_id; i < args->n_points; i += args->n_threads) {
        for (size_t j = i + 1; j < args->n_points; ++j) {
            for (size_t k = j + 1; k < args->n_points; ++k) {
                double area = triangle_area(&args->points[i], &args->points[j], &args->points[k]);
                if (area > args->max_area) {
                    args->max_area = area;
                    args->best_points[0] = args->points[i];
                    args->best_points[1] = args->points[j];
                    args->best_points[2] = args->points[k];
                }
            }
        }
    }
    
    write_formatted("Thread %zu finished. Local max area: %.6f\n", args->thread_id, args->max_area);
    
    pthread_mutex_lock(args->mutex);
    if (args->max_area > *args->global_max_area) {
        *args->global_max_area = args->max_area;
        args->global_best_points[0] = args->best_points[0];
        args->global_best_points[1] = args->best_points[1];
        args->global_best_points[2] = args->best_points[2];
    }
    (*args->completed_threads)++;
    pthread_mutex_unlock(args->mutex);
    
    return NULL;
}

static void find_max_triangle_parallel(Point3D *points, size_t n_points, 
                                     double *max_area, Point3D best_points[3],
                                     size_t n_threads) {
    *max_area = -1.0;
    size_t completed_threads = 0;
    
    pthread_t *threads = malloc(n_threads * sizeof(pthread_t));
    ThreadArgs *thread_args = malloc(n_threads * sizeof(ThreadArgs));
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    
    write_formatted("Creating %zu threads for %zu points...\n", n_threads, n_points);
    
    for (size_t i = 0; i < n_threads; ++i) {
        thread_args[i] = (ThreadArgs){
            .thread_id = i,
            .n_threads = n_threads,
            .points = points,
            .n_points = n_points,
            .max_area = -1.0,
            .mutex = &mutex,
            .global_max_area = max_area,
            .global_best_points = best_points,
            .completed_threads = &completed_threads
        };
        
        int result = pthread_create(&threads[i], NULL, find_max_triangle_worker, &thread_args[i]);
        if (result != 0) {
            write_error("Error creating thread\n");
        }
    }
    
    write_message("Waiting for threads to complete...\n");
    
    for (size_t i = 0; i < n_threads; ++i) {
        pthread_join(threads[i], NULL);
    }
    
    write_formatted("All %zu threads completed\n", completed_threads);
    
    pthread_mutex_destroy(&mutex);
    free(thread_args);
    free(threads);
}

static void generate_random_points(Point3D *points, size_t n_points) {
    srand(time(NULL));
    for (size_t i = 0; i < n_points; ++i) {
        points[i].x = (double)rand() / RAND_MAX * 100.0;
        points[i].y = (double)rand() / RAND_MAX * 100.0;
        points[i].z = (double)rand() / RAND_MAX * 100.0;
    }
}

static double get_current_time() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

int main(int argc, char **argv) {
    size_t n_points = 200;
    size_t n_threads = sysconf(_SC_NPROCESSORS_ONLN);
    
    if (argc > 1) {
        n_points = atoi(argv[1]);
        if (n_points < 3) {
            write_error("Error: Need at least 3 points\n");
            return 1;
        }
    }
    
    if (argc > 2) {
        n_threads = atoi(argv[2]);
        if (n_threads < 1) {
            write_error("Error: Need at least 1 thread\n");
            return 1;
        }
    }
    
    write_formatted("Parallel version - Points: %zu, Threads: %zu\n", n_points, n_threads);
    
    Point3D *points = malloc(n_points * sizeof(Point3D));
    generate_random_points(points, n_points);
    
    double start_time = get_current_time();
    
    double max_area;
    Point3D best_points[3];
    find_max_triangle_parallel(points, n_points, &max_area, best_points, n_threads);
    
    double end_time = get_current_time();
    double execution_time = end_time - start_time;
    
    write_formatted("Maximum triangle area: %.6f\n", max_area);
    write_message("Points forming the triangle:\n");
    write_formatted("  A: (%.2f, %.2f, %.2f)\n", best_points[0].x, best_points[0].y, best_points[0].z);
    write_formatted("  B: (%.2f, %.2f, %.2f)\n", best_points[1].x, best_points[1].y, best_points[1].z);
    write_formatted("  C: (%.2f, %.2f, %.2f)\n", best_points[2].x, best_points[2].y, best_points[2].z);
    write_formatted("Execution time: %.6f seconds\n", execution_time);
    
    free(points);
    return 0;
}