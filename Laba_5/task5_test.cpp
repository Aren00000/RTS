#include <iostream>
#include <thread>
#include <vector>
#include <cstdlib>
#include "my_mutex.h"

MyMutex m;
long long counter = 0;

void worker(bool use_mutex) {
    for (int i = 0; i < 200000; ++i) {
        if (use_mutex) {
            m.lock();
            counter += 1;
            m.unlock();
        } else {
            counter += 1;
        }
    }
}

int main(int argc, char* argv[]) {
    bool use_mutex = argc > 1 && std::atoi(argv[1]) == 1;
    counter = 0;
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; ++t) threads.emplace_back(worker, use_mutex);
    for (size_t t = 0; t < threads.size(); ++t) threads[t].join();
    std::cout << (use_mutex ? "with MyMutex: " : "without mutex: ") << counter << std::endl;
    return 0;
}