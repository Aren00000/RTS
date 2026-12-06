#include <iostream>
#include <thread>
#include <string>
#include <time.h>
#include <cstdlib>

void Func(std::string name) {
    long double i = 0;
    clock_t start = clock();
    while (clock() - start < CLOCKS_PER_SEC) {
        i += 1e-9L;
    }
    std::cout << name << ": " << i << std::endl;
}

int main() {
    std::thread thread1(Func, "t1");
    std::thread thread2(Func, "t2");
    std::thread thread3(Func, "t3");
    thread1.join();
    thread2.join();
    thread3.join();
    system("pause");
    return 0;
}