#include <iostream>
#include <thread>
#include <string>
#include <chrono>
#include <cstdlib>
#include "my_mutex.h"

MyMutex m;
int dishes[3] = {3000, 3000, 3000};
long long eaten[3] = {0, 0, 0};
bool burst[3] = {false, false, false};
bool ate[3] = {false, false, false};
int done_eaters = 0;
int phase = 0;
bool finished = false;
std::string outcome;
int efficiency_factor = 2;
int gluttony = 2;

void cook() {
    auto start = std::chrono::steady_clock::now();
    long long round = 0;
    int day = 0;
    while (true) {
        auto deadline = start + std::chrono::milliseconds(round + 1);
        while (std::chrono::steady_clock::now() < deadline) std::this_thread::yield();
        m.lock();
        if (finished) { m.unlock(); break; }
        while (phase == 1 && !finished) { m.unlock(); std::this_thread::yield(); m.lock(); }
        if (finished) { m.unlock(); break; }
        for (int d = 0; d < 3; ++d) dishes[d] += efficiency_factor;
        for (int d = 0; d < 3; ++d) ate[d] = false;
        done_eaters = 0;
        phase = 1;
        ++round;
        int new_day = (int)(round / 1000);
        if (new_day != day) {
            day = new_day;
            std::cout << "Day " << day << std::endl;
        }
        if (round >= 5000) {
            finished = true;
            outcome = "Кук уволился сам!";
        }
        m.unlock();
    }
}

void fat(int i) {
    while (true) {
        m.lock();
        if (finished) { m.unlock(); break; }
        if (phase == 1 && !ate[i]) {
            if (!burst[i]) {
                int take = gluttony;
                if (take > dishes[i]) take = dishes[i];
                dishes[i] -= take;
                eaten[i] += take;
                if (eaten[i] > 10000) burst[i] = true;
                if (dishes[i] == 0) {
                    finished = true;
                    outcome = "Кука уволили";
                }
                int bc = 0;
                for (int k = 0; k < 3; ++k) if (burst[k]) ++bc;
                if (bc == 3) {
                    finished = true;
                    outcome = "Кук не получил зарплату";
                }
            }
            ate[i] = true;
            ++done_eaters;
            if (done_eaters == 3) phase = 0;
            m.unlock();
        } else {
            m.unlock();
            std::this_thread::yield();
        }
    }
}

int main(int argc, char* argv[]) {
    int set = argc > 1 ? std::atoi(argv[1]) : 3;
    if (set == 1) { efficiency_factor = 1; gluttony = 3; }
    if (set == 2) { efficiency_factor = 4; gluttony = 4; }
    if (set == 3) { efficiency_factor = 2; gluttony = 2; }
    std::cout << "set " << set << ": efficiency_factor=" << efficiency_factor << " gluttony=" << gluttony << std::endl;
    std::thread t_cook(cook);
    std::thread t1(fat, 0);
    std::thread t2(fat, 1);
    std::thread t3(fat, 2);
    t_cook.join();
    t1.join();
    t2.join();
    t3.join();
    std::cout << "dishes: " << dishes[0] << " " << dishes[1] << " " << dishes[2] << std::endl;
    std::cout << "eaten: " << eaten[0] << " " << eaten[1] << " " << eaten[2] << std::endl;
    std::cout << outcome << std::endl;
    system("pause");
    return 0;
}