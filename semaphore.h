// Гарантирует FIFO

#pragma once

#include <atomic>
#include <cstdint>

class Semaphore {
public:
    void acquire() {
        const auto ticket = next_.fetch_add(1);
        auto current = serving_.load();

        while (current != ticket) {
            serving_.wait(current);
            current = serving_.load();
        }
    }

    void release() {
        serving_.fetch_add(1);
        serving_.notify_all();
    }

private:
    std::atomic<std::uint64_t> next_{0};
    std::atomic<std::uint64_t> serving_{0};
};
