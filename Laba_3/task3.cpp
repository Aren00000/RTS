#include <iostream>
#include <thread>
#include <mutex>
#include <string>
#include <cstdlib>

std::mutex m;
int coins = 101;
int Bob_coins = 0;
int Tom_coins = 0;
int dead_coins = 0;

void coin_sharing(std::string name, int& thief_coins, int& companion_coins) {
    while (true) {
        m.lock();
        if (coins == 0 || (coins == 1 && thief_coins >= companion_coins)) {
            m.unlock();
            break;
        }
        if (coins == 1 || thief_coins <= companion_coins) {
            coins -= 1;
            thief_coins += 1;
            std::cout << name << ": " << thief_coins << " " << companion_coins << " left: " << coins << std::endl;
            m.unlock();
        } else {
            m.unlock();
            std::this_thread::yield();
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc > 1) coins = std::atoi(argv[1]);
    std::thread thread1(coin_sharing, "Bob", std::ref(Bob_coins), std::ref(Tom_coins));
    std::thread thread2(coin_sharing, "Tom", std::ref(Tom_coins), std::ref(Bob_coins));
    thread1.join();
    thread2.join();
    dead_coins = coins;
    std::cout << "Bob: " << Bob_coins << " Tom: " << Tom_coins << " dead: " << dead_coins << " total: " << Bob_coins + Tom_coins + dead_coins << std::endl;
    system("pause");
    return 0;
}