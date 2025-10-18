#include <stdint.h>
#include <stdbool.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>
#include <stdarg.h>
#include <time.h>

typedef struct {
    double x, y, z;
} Point3D;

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

static void find_max_triangle_sequential(Point3D *points, size_t n_points, 
                                       double *max_area, Point3D best_points[3]) {
    *max_area = -1.0;
    
    if (n_points >= 3) {
        best_points[0] = points[0];
        best_points[1] = points[1];
        best_points[2] = points[2];
    }
    
    for (size_t i = 0; i < n_points; ++i) {
        for (size_t j = i + 1; j < n_points; ++j) {
            for (size_t k = j + 1; k < n_points; ++k) {
                double area = triangle_area(&points[i], &points[j], &points[k]);
                if (area > *max_area) {
                    *max_area = area;
                    best_points[0] = points[i];
                    best_points[1] = points[j];
                    best_points[2] = points[k];
                }
            }
        }
    }
}

static void generate_random_points(Point3D *points, size_t n_points) {
    srand((unsigned int)time(NULL));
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

int main(int argc, char **argv) {
    size_t n_points = 100;
    
    if (argc > 1) {
        n_points = atoi(argv[1]);
        if (n_points < 3) {
            write_error("Error: Need at least 3 points\n");
            return 1;
        }
    }
    
    write_formatted("Sequential version - Points: %zu\n", n_points);
    
    Point3D *points = malloc(n_points * sizeof(Point3D));
    if (points == NULL) {
        write_error("Error: Memory allocation failed\n");
        return 1;
    }
    generate_random_points(points, n_points);
    
    double start_time = get_current_time();
    
    double max_area;
    Point3D best_points[3];
    find_max_triangle_sequential(points, n_points, &max_area, best_points);
    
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