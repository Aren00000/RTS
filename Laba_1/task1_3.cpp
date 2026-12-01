#include <iostream>
#include <thread>
#include <string>
#include <chrono>

long long factorial() {
    long long res = 1;
    for (int i = 1; i <= 10; ++i) {
        res *= i;
    }
    return res;
}

void Func(std::string name, volatile long long& sum) {
    for (int i = 0; i < 10000000; ++i) {
        sum += factorial();
    }
}

int main() {
    alignas(64) volatile long long sum1 = 0;
    alignas(64) volatile long long sum2 = 0;

    auto start = std::chrono::high_resolution_clock::now();
    std::thread thread1(Func, "t1", std::ref(sum1));
    std::thread thread2(Func, "t2", std::ref(sum2));
    thread1.join();
    thread2.join();
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;

    std::cout << "threads: " << diff.count() << std::endl;

    alignas(64) volatile long long sum_seq = 0;
    auto start_seq = std::chrono::high_resolution_clock::now();
    Func("seq1", sum_seq);
    Func("seq2", sum_seq);
    auto end_seq = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff_seq = end_seq - start_seq;

    std::cout << "sequential: " << diff_seq.count() << std::endl;

    return 0;
}