// Отдельная благодарность Chat GPT

// g++ -std=c++20 -O2 -g -pthread ai_benchmark.cpp -o bench
// ./bench {mode} {R} {W}
// ./bench fair 4 2
// ./bench readers 4 2
// ./bench writers 4 2

#include "rwlock.h"

#include <algorithm>
#include <barrier>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string_view>
#include <thread>
#include <vector>

using Clock = std::chrono::steady_clock;
constexpr int iterations = 30000;

struct Stats {
    Clock::duration total{};
    Clock::duration longest{};
    long long checksum = 0;
};

void report(const char* label, const std::vector<Stats>& stats, int first, int last) {
    double sum_us = 0;
    double max_us = 0;
    for (int i = first; i < last; ++i) {
        sum_us += std::chrono::duration<double, std::micro>(stats[i].total).count();
        max_us = std::max(max_us, std::chrono::duration<double, std::micro>(stats[i].longest).count());
    }
    std::printf("%s: avg %.3f us, max %.3f us\n", label,
                sum_us / ((last - first) * iterations), max_us);
}

int main(int argc, char** argv) {
    if (argc != 4) {
        std::puts("Usage: ./bench fair|readers|writers reader_count writer_count");
        return 1;
    }
    std::string_view name = argv[1];
    RWLock::Mode mode;
    if (name == "fair") mode = RWLock::Mode::Fair;
    else if (name == "readers") mode = RWLock::Mode::ReadersFirst;
    else if (name == "writers") mode = RWLock::Mode::WritersFirst;
    else return 1;

    int readers = std::atoi(argv[2]);
    int writers = std::atoi(argv[3]);
    if (readers < 1 || writers < 1 || readers > 128 || writers > 128) {
        std::puts("Use 1 to 128 threads per group.");
        return 1;
    }

    const int count = readers + writers;
    RWLock lock(mode);
    int value = 0;
    std::vector<Stats> stats(count);
    std::vector<std::thread> threads;
    Clock::time_point start, finish;
    std::barrier ready(count, [&]() noexcept { start = Clock::now(); });
    std::barrier done(count, [&]() noexcept { finish = Clock::now(); });

    for (int i = 0; i < count; ++i) {
        threads.emplace_back([&, i] {
            const bool reading = i < readers;
            Stats local;
            ready.arrive_and_wait();
            for (int j = 0; j < iterations; ++j) {
                auto before = Clock::now();
                if (reading) lock.AcquireShared();
                else lock.AcquireExclusive();
                auto acquired = Clock::now();

                if (reading) {
                    local.checksum += value;
                    lock.ReleaseShared();
                } else {
                    ++value;
                    lock.ReleaseExclusive();
                }

                auto wait = acquired - before;
                local.total += wait;
                local.longest = std::max(local.longest, wait);
            }
            done.arrive_and_wait();
            stats[i] = local;
        });
    }
    for (auto& thread : threads) thread.join();

    if (value != writers * iterations) {
        std::puts("Counter mismatch");
        return 2;
    }
    long long checksum = 0;
    for (const auto& s : stats) checksum += s.checksum;
    double seconds = std::chrono::duration<double>(finish - start).count();
    std::printf("%s (%dR %dW): %.3f s, %.0f ops/s, checksum %lld\n",
                argv[1], readers, writers, seconds, count * iterations / seconds, checksum);
    report("Read lock ", stats, 0, readers);
    report("Write lock", stats, readers, count);
}
