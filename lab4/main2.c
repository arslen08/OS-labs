#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <dlfcn.h>
#include "functions.h"

typedef int (*gcd_func)(int, int);
typedef float (*pi_func)(int);

void *handle = NULL;
gcd_func gcd_ptr = NULL;
pi_func pi_ptr = NULL;

void print_message(const char *message) {
    write(STDOUT_FILENO, message, strlen(message));
}

void load_library(const char *libname) {
    if (handle) dlclose(handle);
    
    handle = dlopen(libname, RTLD_LAZY);
    if (!handle) {
        char error[100];
        snprintf(error, sizeof(error), "Error: cannot load %s\n", libname);
        print_message(error);
        exit(1);
    }
    
    gcd_ptr = (gcd_func)dlsym(handle, "gcd");
    pi_ptr = (pi_func)dlsym(handle, "pi");
    
    if (!gcd_ptr || !pi_ptr) {
        print_message("Error: cannot load functions\n");
        exit(1);
    }
    
    char msg[100];
    snprintf(msg, sizeof(msg), "Loaded: %s\n", libname);
    print_message(msg);
}

int main() {
    load_library("./libfunc2.so");
    int current_lib = 2;
    char buffer[256];
    int a, b, k;
    print_message("Program 2: Dynamic loading\n");
    print_message("Commands: 0=switch, 1 a b=GCD, 2 k=Pi\n");
    print_message("Ctrl+C to exit\n\n");

    while (1) {
        print_message("> ");
        ssize_t bytes = read(STDIN_FILENO, buffer, sizeof(buffer) - 1);
        
        if (bytes <= 0) break;
        
        buffer[bytes] = '\0';
        
        if (buffer[0] == '0') {
            current_lib = (current_lib == 1) ? 2 : 1; 
            
            if (current_lib == 1) {
                load_library("./libfunc1.so");
                print_message("Switched to: Euclidean + Leibniz\n");
            } else {
                load_library("./libfunc2.so");
                print_message("Switched to: Naive + Wallis\n");
            }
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
                snprintf(result, sizeof(result), "GCD(%d, %d) = %d\n", a, b, gcd_ptr(a, b));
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
                snprintf(result, sizeof(result), "Pi(%d) = %f\n", k, pi_ptr(k));
                print_message(result);
            } else {
                print_message("Error: need positive number\n");
            }
        } else if (buffer[0] != '\n') {
            print_message("Unknown command\n");
        }
    }
    
    if (handle) dlclose(handle);
    
    return 0;
}