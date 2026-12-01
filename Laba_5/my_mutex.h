#pragma once

#include <atomic>
#include <thread>

class MyMutex {
public:
    MyMutex() : state(false) {}

    void lock() {
        bool expected = false;
        while (!state.compare_exchange_weak(expected, true, std::memory_order_acquire, std::memory_order_relaxed)) {
            expected = false;
            std::this_thread::yield();
        }
    }

    void unlock() {
        state.store(false, std::memory_order_release);
    }

    bool try_lock() {
        bool expected = false;
        return state.compare_exchange_strong(expected, true, std::memory_order_acquire, std::memory_order_relaxed);
    }

private:
    std::atomic<bool> state;
};