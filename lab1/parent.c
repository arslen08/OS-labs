#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <string.h>
#include <fcntl.h>

int main() {
    int pipe1[2];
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
        write(STDERR_FILENO, error, strlen(error));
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
        write(STDERR_FILENO, message, msg_len);
        exit(EXIT_FAILURE);
    }

    if (pipe(pipe1) == -1) {
        const char *error = "Failed to create pipe\n";
        write(STDERR_FILENO, error, strlen(error));
        close(file_fd);
        exit(EXIT_FAILURE);
    }

    pid = fork();
    if (pid == -1) {
        const char *error = "Failed to create a process\n";
        write(STDERR_FILENO, error, strlen(error));
        close(file_fd);
        close(pipe1[0]);
        close(pipe1[1]);
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        close(pipe1[0]);
        if (dup2(file_fd, STDIN_FILENO) == -1) {
            const char *error = "Failed to redirect stdin\n";
            write(STDERR_FILENO, error, strlen(error));
            exit(EXIT_FAILURE);
        }

        if (dup2(pipe1[1], STDOUT_FILENO) == -1) {
            const char *error = "Failed to redirect stdout\n";
            write(STDERR_FILENO, error, strlen(error));
            exit(EXIT_FAILURE);
        }

        close(file_fd);
        close(pipe1[1]);
        
        char *args[] = {"./child", NULL};
        char *envp[] = {NULL};

        execve("./child", args, envp);

        const char *error = "Failed to execute child\n";
        write(STDERR_FILENO, error, strlen(error));
        exit(EXIT_FAILURE);
    } else {
        close(pipe1[1]);
        close(file_fd);

        // Stream child's output directly to stdout
        while ((bytes_read = read(pipe1[0], buffer, sizeof(buffer))) > 0) {
            write(STDOUT_FILENO, buffer, bytes_read);
        }

        int status;
        waitpid(pid, &status, 0);
        if (!(WIFEXITED(status) && WEXITSTATUS(status) == 0)) {
            int exit_status = WEXITSTATUS(status);
            msg_len = snprintf(message, sizeof(message), "Child process exited with status %d\n", exit_status);
            write(STDERR_FILENO, message, msg_len);
        }

        close(pipe1[0]);
    }

    return 0;
}