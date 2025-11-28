#include "functions.h"

int gcd(int a, int b) {
    int min = a < b ? a : b;
    
    for (int i = min; i >= 1; --i) {
        if (a % i == 0 && b % i == 0) {
            return i;
        }
    }

    return 1;
}

float pi(int k) {
    float product = 1.0;

    for (int i = 1; i <= k; ++i) {
        float numerator = 4.0 * i * i;
        float denominator = numerator - 1.0;
        product *= numerator / denominator;
    }

    return 2.0 * product;
}