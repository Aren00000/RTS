#include <coroutine>
#include <iostream>
#include <thread>
#include <chrono>
#include <cstdlib>

struct promise_type {
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }
    void return_void() {}
    void unhandled_exception() {}
    auto get_return_object() {
        return std::coroutine_handle<promise_type>::from_promise(*this);
    }
};

struct task {
    std::coroutine_handle<promise_type> handle;
    task(std::coroutine_handle<promise_type> h) : handle(h) {}
    ~task() { if (handle) handle.destroy(); }
    void resume() { handle.resume(); }
};

namespace std {
    template <>
    struct coroutine_traits<task, int> {
        using promise_type = ::promise_type;
    };
}

task coro_func(int n) {
    while (true) {
        std::cout << n++ << ' ';
        co_await std::suspend_always{};
    }
}

int main() {
    task t = coro_func(7);
    for (int i = 0; i < 10; ++i) {
        t.handle.resume();
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    std::cout << std::endl;
    system("pause");
    return 0;
}