#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <sys/stat.h>

#define SHM_SIZE sizeof(shared_data_t)

typedef struct {
    float sum;
    char ready;
} shared_data_t;

static void process_line_and_write_sum(const char *line_start, size_t line_len, float *sum) {
    const char *ptr = line_start;
    const char *end = line_start + line_len;
    char *endptr = NULL;

    while (ptr < end) {
        while (ptr < end && isspace((unsigned char)*ptr)) ptr++;
        if (ptr >= end) break;
        
        float number = strtof(ptr, &endptr);
        if ((const char *)endptr == ptr) {
            ptr++;
        } else {
            *sum += number;
            ptr = endptr;
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        const char *error = "Usage: client <shm_name> <sem_name>\n";
        write(STDERR_FILENO, error, strlen(error));
        exit(EXIT_FAILURE);
    }
    
    char *shm_name = argv[1];
    char *sem_name = argv[2];
    char buffer[2048];
    size_t buf_len = 0;
    float total_sum = 0.0f;
    int shm_fd = shm_open(shm_name, O_RDWR, 0666);
    
    if (shm_fd == -1) {
        const char *error = "shm_open failed in client\n";
        write(STDERR_FILENO, error, strlen(error));
        exit(EXIT_FAILURE);
    }
    
    shared_data_t *shared_data = mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, 
                                    MAP_SHARED, shm_fd, 0);
    if (shared_data == MAP_FAILED) {
        const char *error = "mmap failed in client\n";
        write(STDERR_FILENO, error, strlen(error));
        close(shm_fd);
        exit(EXIT_FAILURE);
    }
    
    sem_t *sem = sem_open(sem_name, 0);

    if (sem == SEM_FAILED) {
        const char *error = "sem_open failed in client\n";
        write(STDERR_FILENO, error, strlen(error));
        munmap(shared_data, SHM_SIZE);
        close(shm_fd);
        exit(EXIT_FAILURE);
    }
    
    for (;;) {
        ssize_t n = read(STDIN_FILENO, buffer + buf_len, sizeof(buffer) - buf_len);

        if (n == 0) {
            if (buf_len > 0) {
                process_line_and_write_sum(buffer, buf_len, &total_sum);
            }
            break;
        }

        if (n < 0) {
            const char *error = "Error reading input\n";
            write(STDERR_FILENO, error, strlen(error));
            break;
        }

        buf_len += (size_t)n;
        size_t start = 0;
        
        for (size_t i = 0; i < buf_len; i++) {
            if (buffer[i] == '\n') {
                size_t line_len = i - start;
                process_line_and_write_sum(buffer + start, line_len, &total_sum);
                start = i + 1;
            }
        }

        if (start > 0) {
            size_t remaining = buf_len - start;
            memmove(buffer, buffer + start, remaining);
            buf_len = remaining;
        }

        if (buf_len == sizeof(buffer)) {
            process_line_and_write_sum(buffer, buf_len, &total_sum);
            buf_len = 0;
        }
    }

    shared_data->sum = total_sum;
    shared_data->ready = 1;

    sem_post(sem);
    
    munmap(shared_data, SHM_SIZE);
    close(shm_fd);
    sem_close(sem);
    
    return 0;
}