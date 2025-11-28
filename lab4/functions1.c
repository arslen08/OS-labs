#include "functions.h"

int gcd(int a, int b) {
    while (b != 0) {
        int temp = b;
        b = a % b;
        a = temp;
    }

    return a;
}

float pi(int k) {
    float sum = 0.0;
    int sign = 1; 

    for (int i = 0; i < k; i++) {
        sum += sign / (2.0 * i + 1.0);
        sign *= -1;
    }

    return 4.0 * sum;
}