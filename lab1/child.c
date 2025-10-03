#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>

static void process_line_and_write_sum(const char *line_start, size_t line_len) {
    const char *ptr = line_start;
    const char *end = line_start + line_len;
    char *endptr = NULL;
    float sum = 0.0f;

    while (ptr < end) {
        while (ptr < end && isspace((unsigned char)*ptr)) {
            ptr++;
        }
        if (ptr >= end) {
            break;
        }
        float number = strtof(ptr, &endptr);
        if ((const char *)endptr == ptr) {
            ptr++;
        } else {
            sum += number;
            ptr = endptr;
        }
    }

    char out[64];
    int out_len = snprintf(out, sizeof(out), "%.6f\n", sum);
    if (out_len > 0) {
        write(STDOUT_FILENO, out, (size_t)out_len);
    }
}

int main(void) {
    char buffer[2048];
    size_t buf_len = 0;

    for (;;) {
        ssize_t n = read(STDIN_FILENO, buffer + buf_len, sizeof(buffer) - buf_len);
        if (n == 0) {
            if (buf_len > 0) {
                process_line_and_write_sum(buffer, buf_len);
            }
            break;
        }
        if (n < 0) {
            const char *msg = "Error reading input\n";
            write(STDERR_FILENO, msg, strlen(msg));
            return EXIT_FAILURE;
        }

        buf_len += (size_t)n;

        size_t start = 0;
        for (size_t i = 0; i < buf_len; i++) {
            if (buffer[i] == '\n') {
                size_t line_len = i - start;
                process_line_and_write_sum(buffer + start, line_len);
                start = i + 1;
            }
        }

        if (start > 0) {
            size_t remaining = buf_len - start;
            memmove(buffer, buffer + start, remaining);
            buf_len = remaining;
        }

        if (buf_len == sizeof(buffer)) {
            process_line_and_write_sum(buffer, buf_len);
            buf_len = 0;
        }
    }

    return 0;
}