#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "functions.h"

void print_message(const char *message) {
    write(STDOUT_FILENO, message, strlen(message));
}

int main() {
    char buffer[256];
    int a, b, k;
    
    print_message("Program 1: Static linking with library\n");
    print_message("Available commands:\n");
    print_message("0 - info\n");
    print_message("1 a b - GCD(a, b)\n");
    print_message("2 k - Pi with k iterations\n");
    print_message("Ctrl+C to exit\n\n");

    while (1) {
        print_message("> ");
        ssize_t bytes = read(STDIN_FILENO, buffer, sizeof(buffer) - 1);
        
        if (bytes <= 0) break;
        
        buffer[bytes] = '\0';
        
        if (buffer[0] == '0') {
            print_message("Using: Euclidean Algorithm + Leibniz Series\n");
        } else if (buffer[0] == '1') {
            char *ptr = buffer + 1;
            a = 0;
            b = 0;
            
            while (*ptr == ' ') ptr++;
            
            while (*ptr >= '0' && *ptr <= '9') {
                a = a * 10 + (*ptr - '0');
                ptr++;
            }
            
            while (*ptr == ' ') ptr++;
            
            while (*ptr >= '0' && *ptr <= '9') {
                b = b * 10 + (*ptr - '0');
                ptr++;
            }
            
            while (*ptr != '\0' && *ptr != '\n') {
                ptr++;
            }

            if (a > 0 && b > 0) {
                char result[100];
                snprintf(result, sizeof(result), "GCD(%d, %d) = %d\n", a, b, gcd(a, b));
                print_message(result);
            } else {
                print_message("Error: need positive numbers\n");
            }
        } else if (buffer[0] == '2') {
            char *ptr = buffer + 1;
            k = 0;
            
            while (*ptr == ' ') ptr++;
            
            while (*ptr >= '0' && *ptr <= '9') {
                k = k * 10 + (*ptr - '0');
                ptr++;
            }
            
            while (*ptr != '\0' && *ptr != '\n') {
                ptr++;
            }

            if (k > 0) {
                char result[100];
                snprintf(result, sizeof(result), "Pi(%d) = %f\n", k, pi(k));
                print_message(result);
            } else {
                print_message("Error: need positive number\n");
            }
        } else if (buffer[0] != '\n') {
            print_message("Unknown command\n");
        }
    }
    
    return 0;
}