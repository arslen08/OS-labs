#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <fcntl.h>

int main() {
    int pipefd[2];
    pid_t pid;
    int file_fd;
    char filename[256];
    char buffer[1024];
    
    ssize_t bytes_read;
    char message[1024];
    int msg_len;

    const char *string = "Enter the filename: ";
    write(STDOUT_FILENO, string, strlen(string));

    bytes_read = read(STDIN_FILENO, filename, sizeof(filename));
    if (bytes_read <= 0) {
        const char *error = "Error reading filename\n";
        write(STDOUT_FILENO, error, strlen(error));
        exit(EXIT_FAILURE);
    }

    if (filename[bytes_read - 1] == '\n') {
        filename[bytes_read - 1] = '\0';
    } else {
        filename[bytes_read] = '\0';
    }

    file_fd = open(filename, O_RDONLY);
    if (file_fd == -1) {
        msg_len = snprintf(message, sizeof(message), "Failed to open %s\n", filename);
        write(STDOUT_FILENO, message, msg_len);
        exit(EXIT_FAILURE);
    }

    if (pipe(pipefd) == -1) {
        const char *error = "Failed to create pipe\n";
        write(STDOUT_FILENO, error, strlen(error));
        close(file_fd);
        exit(EXIT_FAILURE);
    }

    pid = fork();
    if (pid == -1) {
        const char *error = "Failed to create a proccess\n";
        write(STDOUT_FILENO, error, strlen(error));
        close(file_fd);
        close(pipefd[0]);
        close(pipefd[1]);
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        close(pipefd[0]);
        if (dup2(file_fd, STDIN_FILENO) == -1) {
            const char *error = "Failed to redirect stdin\n";
            write(STDOUT_FILENO, error, strlen(error));
            exit(EXIT_FAILURE);
        }

        if (dup2(pipefd[1], STDOUT_FILENO) == -1) {
            const char *error = "Failed to redirect stdout\n";
            write(STDOUT_FILENO, error, strlen(error));
            exit(EXIT_FAILURE);
        }

        close(file_fd);
        close(pipefd[1]);
        
        char *args[] = {"./child", NULL};
        char *envp[] = {NULL};

        execve("./child", args, envp);

        const char *error = "Failed to execute child\n";
        write(STDOUT_FILENO, error, strlen(error));
        exit(EXIT_FAILURE);
    } else {
        close(pipefd[1]);
        close(file_fd);

        int status;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            bytes_read = read(pipefd[0], buffer, sizeof(buffer) - 1);
            if (bytes_read > 0) {
                buffer[bytes_read] = '\0';
                msg_len = snprintf(message, sizeof(message), "Sum of numbers: %s\n", buffer);
                write(STDOUT_FILENO, message, msg_len);
            } else {
                const char *error = "Failed to read result\n";
                write(STDOUT_FILENO, error, strlen(error));
            }
        } else {
            int exit_status = WEXITSTATUS(status);
            msg_len = snprintf(message, sizeof(message), "Child process exited with status %d\n", exit_status);
            write(STDOUT_FILENO, message, msg_len);
        }

        close(pipefd[0]);
    }

    return 0;
}