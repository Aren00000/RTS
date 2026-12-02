#include <iostream>
#include <iomanip>
#include <thread>
#include <atomic>
#include <vector>
#include <random>
#include <chrono>
#include <cmath>
#include <string>
#include <cstdlib>
#include <windows.h>
#include <psapi.h>
#include "lock_free_stack.h"

struct Position {
    double x;
    double y;
};

static const int N = 1000;
static const double STEP = 4.0 / N;
static const double EPS = 1e-9;
static const int READERS = 4;
static const int DURATION_SEC = 30;
static const unsigned int SEED = 20261203u;

static double parabola(double x) {
    return 4.0 * x - x * x;
}

static int index_of(double x) {
    return static_cast<int>(std::llround(x / STEP));
}

struct ReaderStats {
    unsigned long long snapshots = 0;
    unsigned long long unique = 0;
    unsigned long long nodes = 0;
    unsigned long long violations = 0;
    int max_size = 0;
    std::string first_error;
};

static bool check_snapshot(const LockFreeStack<Position>::Node* head, int& size, std::string& err) {
    size = 0;
    int prev_index = -1;
    for (const LockFreeStack<Position>::Node* p = head; p != nullptr; p = p->next.get()) {
        double x = p->data.x;
        double y = p->data.y;
        if (!std::isfinite(x) || !std::isfinite(y)) {
            err = "non-finite coordinate";
            return false;
        }
        if (x < -EPS || x > 4.0 + EPS) {
            err = "x out of range [0,4]";
            return false;
        }
        int idx = index_of(x);
        if (idx < 0 || idx > N) {
            err = "index out of range";
            return false;
        }
        double grid_x = 4.0 * idx / N;
        if (std::fabs(x - grid_x) > EPS) {
            err = "x is not on the grid";
            return false;
        }
        if (std::fabs(y - parabola(x)) > EPS) {
            err = "y does not satisfy parabola";
            return false;
        }
        if (prev_index >= 0 && prev_index - idx != 1) {
            err = "step between neighbours is not constant";
            return false;
        }
        prev_index = idx;
        ++size;
    }
    return true;
}

static void writer_thread(LockFreeStack<Position>& stack, std::atomic<bool>& running,
                          std::atomic<unsigned long long>& versions) {
    std::mt19937 rng(SEED);
    std::uniform_int_distribution<int> add_dist(1, 8);
    std::uniform_int_distribution<int> rem_dist(0, 7);
    unsigned long long local = 0;
    Position tmp;
    while (running.load(std::memory_order_relaxed)) {
        auto h = stack.snapshot();
        int top = h ? index_of(h->data.x) : -1;
        if (top >= N) {
            int rem = 1 + rem_dist(rng);
            for (int k = 0; k < rem; ++k) {
                if (stack.pop(tmp)) ++local;
            }
            continue;
        }
        int add = add_dist(rng);
        for (int k = 0; k < add; ++k) {
            h = stack.snapshot();
            top = h ? index_of(h->data.x) : -1;
            if (top >= N) break;
            int ni = top + 1;
            double x = 4.0 * ni / N;
            stack.push(Position{x, parabola(x)});
            ++local;
        }
        int rem = rem_dist(rng);
        for (int k = 0; k < rem; ++k) {
            if (stack.pop(tmp)) ++local;
        }
    }
    versions.store(local);
}

static void reader_thread(LockFreeStack<Position>& stack, std::atomic<bool>& running, ReaderStats& st) {
    const LockFreeStack<Position>::Node* last = nullptr;
    while (running.load(std::memory_order_relaxed)) {
        auto snap = stack.snapshot();
        if (snap.get() != last) {
            ++st.unique;
            last = snap.get();
        }
        int size = 0;
        std::string err;
        bool ok = check_snapshot(snap.get(), size, err);
        ++st.snapshots;
        st.nodes += static_cast<unsigned long long>(size);
        if (size > st.max_size) st.max_size = size;
        if (!ok) {
            ++st.violations;
            if (st.first_error.empty()) st.first_error = err;
        }
    }
}

int main() {
    std::cout << "=== Lab X: lock-free stack stress test ===" << std::endl;
    std::cout << "Parabola: y = 4*x - x*x on [0, 4]" << std::endl;
    std::cout << std::fixed << std::setprecision(9);
    std::cout << "N=" << N << "  h=" << STEP << "  eps=" << EPS << std::endl;
    std::cout << "Readers=" << READERS << "  duration=" << DURATION_SEC << "s  seed=" << SEED << std::endl;
    std::cout << "Running..." << std::endl;

    LockFreeStack<Position> stack;
    std::atomic<bool> running(true);
    std::atomic<unsigned long long> versions(0);
    std::vector<ReaderStats> stats(READERS);

    std::thread w(writer_thread, std::ref(stack), std::ref(running), std::ref(versions));
    std::vector<std::thread> readers;
    for (int i = 0; i < READERS; ++i) {
        readers.emplace_back(reader_thread, std::ref(stack), std::ref(running), std::ref(stats[i]));
    }

    double sum_mb = 0.0;
    double peak_mb = 0.0;
    int samples = 0;
    auto start = std::chrono::steady_clock::now();
    while (std::chrono::duration_cast<std::chrono::seconds>(
               std::chrono::steady_clock::now() - start).count() < DURATION_SEC) {
        PROCESS_MEMORY_COUNTERS pmc;
        ZeroMemory(&pmc, sizeof(pmc));
        pmc.cb = sizeof(pmc);
        if (GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
            double mb = static_cast<double>(pmc.WorkingSetSize) / (1024.0 * 1024.0);
            sum_mb += mb;
            ++samples;
            if (mb > peak_mb) peak_mb = mb;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    running.store(false);
    w.join();
    for (auto& t : readers) t.join();

    unsigned long long total_violations = 0;
    std::cout << "--- Results ---" << std::endl;
    std::cout << "Writer versions published: " << versions.load() << std::endl;
    for (int i = 0; i < READERS; ++i) {
        std::cout << "Reader " << i
                  << ": snapshots=" << stats[i].snapshots
                  << " unique=" << stats[i].unique
                  << " nodes=" << stats[i].nodes
                  << " maxsize=" << stats[i].max_size
                  << " violations=" << stats[i].violations << std::endl;
        total_violations += stats[i].violations;
        if (!stats[i].first_error.empty()) {
            std::cout << "  first error: " << stats[i].first_error << std::endl;
        }
    }
    std::cout << "Total violations: " << total_violations << std::endl;
    std::cout << std::setprecision(3);
    if (samples > 0) {
        std::cout << "Memory avg=" << (sum_mb / samples) << " MB peak=" << peak_mb << " MB" << std::endl;
    }
    int final_size = 0;
    std::string err;
    check_snapshot(stack.snapshot().get(), final_size, err);
    std::cout << "Final stack size: " << final_size << std::endl;
    std::cout << (total_violations == 0 ? "RESULT: CONSISTENT" : "RESULT: VIOLATIONS FOUND") << std::endl;
    system("pause");
    return 0;
}