#include <coroutine>
#include <iostream>
#include <chrono>
#include <thread>
#include <string>
#include <cstdlib>

struct promise_type {
    int current_value = 0;
    auto get_return_object() {
        return std::coroutine_handle<promise_type>::from_promise(*this);
    }
    std::suspend_always initial_suspend() { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
    std::suspend_always yield_value(int value) {
        current_value = value;
        return {};
    }
};

struct task {
    std::coroutine_handle<promise_type> handle;
    task(std::coroutine_handle<promise_type> h) : handle(h) {}
    ~task() { if (handle) handle.destroy(); }
    void resume() { handle.resume(); }
    bool done() const { return handle.done(); }
    int get_value() const { return handle.promise().current_value; }
};

namespace std {
    template <>
    struct coroutine_traits<task, int> {
        using promise_type = ::promise_type;
    };
}

task coro(int steps) {
    for (int i = 1; i <= steps; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        co_yield i;
    }
}

void draw_bar(int percent) {
    const int width = 40;
    const std::string name = "Aren";
    int filled = width * percent / 100;
    std::string line = "[";
    for (int i = 0; i < width; ++i) {
        if (i < filled) line += name[i % name.size()];
        else line += ' ';
    }
    line += "] ";
    line += std::to_string(percent);
    line += "%";
    std::cout << line << std::endl;
}

int main() {
    const int steps = 20;
    task t = coro(steps);
    while (!t.done()) {
        t.resume();
        if (!t.done()) draw_bar(t.get_value() * 100 / steps);
    }
    std::cout << "work finished" << std::endl;
    system("pause");
    return 0;
}