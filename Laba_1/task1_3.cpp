#include <iostream>
#include <thread>
#include <string>
#include <time.h>

long long factorial() {
    long long res = 1;
    for (int i = 1; i <= 10; ++i) {
        res *= i;
    }
    return res;
}

void Func(std::string name) {
    long long sum = 0;
    for (int i = 0; i < 10000000; ++i) {
        sum += factorial();
    }
    std::cout << name << ": " << sum << std::endl;
}

int main() {
    clock_t start = clock();
    std::thread thread1(Func, "t1");
    std::thread thread2(Func, "t2");
    thread1.join();
    thread2.join();
    clock_t end = clock();
    std::cout << "threads: " << (double)(end - start) / CLOCKS_PER_SEC << std::endl;

    clock_t start_seq = clock();
    Func("seq1");
    Func("seq2");
    clock_t end_seq = clock();
    std::cout << "sequential: " << (double)(end_seq - start_seq) / CLOCKS_PER_SEC << std::endl;

    return 0;
}