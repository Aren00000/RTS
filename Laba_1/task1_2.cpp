#include <iostream>
#include <time.h>

long long factorial() {
    long long res = 1;
    for (int i = 1; i <= 10; ++i) {
        res *= i;
    }
    return res;
}

int main() {
    volatile long long sum = 0;
    clock_t start = clock();
    for (int i = 0; i < 10000000; ++i) {
        sum += factorial();
    }
    clock_t end = clock();
    double seconds = (double)(end - start) / CLOCKS_PER_SEC;
    std::cout << sum << std::endl;
    std::cout << seconds << std::endl;
    return 0;
}