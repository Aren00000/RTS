#pragma once
#include <atomic>
#include <memory>
#include <utility>

template <typename T>
class LockFreeStack {
public:
    struct Node {
        T data;
        std::shared_ptr<const Node> next;
        Node(const T& v, std::shared_ptr<const Node> n) : data(v), next(std::move(n)) {}
    };
    using NodePtr = std::shared_ptr<const Node>;

    LockFreeStack() = default;

    void push(const T& value) {
        NodePtr old = std::atomic_load_explicit(&head_, std::memory_order_acquire);
        for (;;) {
            NodePtr node = std::make_shared<const Node>(value, old);
            if (std::atomic_compare_exchange_weak_explicit(&head_, &old, node,
                    std::memory_order_release, std::memory_order_acquire)) {
                return;
            }
        }
    }

    bool pop(T& out) {
        NodePtr old = std::atomic_load_explicit(&head_, std::memory_order_acquire);
        for (;;) {
            if (!old) return false;
            NodePtr next = old->next;
            if (std::atomic_compare_exchange_weak_explicit(&head_, &old, next,
                    std::memory_order_release, std::memory_order_acquire)) {
                out = old->data;
                return true;
            }
        }
    }

    NodePtr snapshot() const {
        return std::atomic_load_explicit(&head_, std::memory_order_acquire);
    }

private:
    std::shared_ptr<const Node> head_;
};