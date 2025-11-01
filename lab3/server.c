#define _XOPEN_SOURCE 500
#include <sys/types.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <sys/stat.h>
#include <time.h>
#include <stdio.h> 

#define SHM_SIZE sizeof(shared_data_t)
#define BUFFER_SIZE 256

typedef struct {
    float sum;
    char ready;
} shared_data_t;

void generate_unique_name(char* prefix, char* output, size_t size) {
    pid_t pid = getpid();
    time_t now = time(NULL);
    int len = snprintf(output, size, "%s_%d_%ld", prefix, pid, now);
    
    if (len < 0 || (size_t)len >= size) {
        output[0] = '\0';
    }
}

int main() {
    char filename[BUFFER_SIZE];
    char shm_name[BUFFER_SIZE];
    char sem_name[BUFFER_SIZE];
    char message[BUFFER_SIZE];
    int file_fd, shm_fd;
    pid_t pid;
    ssize_t bytes_read;

    generate_unique_name("sum_shm", shm_name, sizeof(shm_name));
    generate_unique_name("sum_sem", sem_name, sizeof(sem_name));

    const char *prompt = "Enter the filename: ";
    write(STDOUT_FILENO, prompt, strlen(prompt));

    bytes_read = read(STDIN_FILENO, filename, sizeof(filename));
    
    if (bytes_read <= 0) {
        const char *error = "Error reading filename\n";
        write(STDOUT_FILENO, error, strlen(error));
        exit(EXIT_FAILURE);
    }
    
    if (bytes_read > 0 && filename[bytes_read - 1] == '\n') {
        filename[bytes_read - 1] = '\0';
    } else if (bytes_read < (ssize_t)sizeof(filename)) {
        filename[bytes_read] = '\0';
    }

    file_fd = open(filename, O_RDONLY);

    if (file_fd == -1) {
        int msg_len = snprintf(message, sizeof(message), "Failed to open %s\n", filename);

        if (msg_len > 0) {
            write(STDOUT_FILENO, message, (size_t)msg_len);
        }

        exit(EXIT_FAILURE);
    }
    
    shm_fd = shm_open(shm_name, O_CREAT | O_RDWR, 0666);

    if (shm_fd == -1) {
        const char *error = "shm_open failed\n";
        write(STDOUT_FILENO, error, strlen(error));
        close(file_fd);
        exit(EXIT_FAILURE);
    }
    
    if (ftruncate(shm_fd, SHM_SIZE) == -1) {
        const char *error = "ftruncate failed\n";
        write(STDOUT_FILENO, error, strlen(error));
        close(file_fd);
        close(shm_fd);
        shm_unlink(shm_name);
        exit(EXIT_FAILURE);
    }
    
    shared_data_t *shared_data = mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, 
                                    MAP_SHARED, shm_fd, 0);
    if (shared_data == MAP_FAILED) {
        const char *error = "mmap failed\n";
        write(STDOUT_FILENO, error, strlen(error));
        close(file_fd);
        close(shm_fd);
        shm_unlink(shm_name);
        exit(EXIT_FAILURE);
    }
    
    shared_data->sum = 0.0f;
    shared_data->ready = 0;
    
    sem_t *sem = sem_open(sem_name, O_CREAT, 0666, 0);

    if (sem == SEM_FAILED) {
        const char *error = "sem_open failed\n";
        write(STDOUT_FILENO, error, strlen(error));
        close(file_fd);
        close(shm_fd);
        munmap(shared_data, SHM_SIZE);
        shm_unlink(shm_name);
        exit(EXIT_FAILURE);
    }
    
    pid = fork();

    if (pid == -1) {
        const char *error = "fork failed\n";
        write(STDOUT_FILENO, error, strlen(error));
        close(file_fd);
        close(shm_fd);
        munmap(shared_data, SHM_SIZE);
        shm_unlink(shm_name);
        sem_close(sem);
        sem_unlink(sem_name);
        exit(EXIT_FAILURE);
    }
    
    if (pid == 0) {
        close(shm_fd);
        
        if (dup2(file_fd, STDIN_FILENO) == -1) {
            const char *error = "dup2 failed\n";
            write(STDERR_FILENO, error, strlen(error));
            exit(EXIT_FAILURE);
        }

        close(file_fd);
        
        char *args[] = {"./client", shm_name, sem_name, NULL};
        execve("./client", args, NULL);
        
        const char *error = "execve failed\n";
        write(STDERR_FILENO, error, strlen(error));
        exit(EXIT_FAILURE);
    } else {
        close(file_fd);
        close(shm_fd);
        
        int status;
        waitpid(pid, &status, 0);
        
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            sem_wait(sem);
            
            char result[64];
            int len = snprintf(result, sizeof(result), "Sum of numbers: %.6f\n", shared_data->sum);
            if (len > 0) {
                write(STDOUT_FILENO, result, (size_t)len);
            }
        } else {
            const char *error = "Child process exited with error\n";
            write(STDOUT_FILENO, error, strlen(error));
        }
        
        munmap(shared_data, SHM_SIZE);
        shm_unlink(shm_name);
        sem_close(sem);
        sem_unlink(sem_name);
    }
    
    return 0;
}