#include "rwlock.h"

#include <cassert>
#include <iostream>
#include <thread>

void test(RWLock::Mode mode) {
    RWLock lock(mode);
    int value = 0;
    int iterations = 1000;

    auto writer = [&] {
        for (int i = 0; i < iterations; ++i) {
            lock.AcquireExclusive();
            ++value;
            lock.ReleaseExclusive();
        }
    };

    auto reader = [&] {
        int previous = 0;

        for (int i = 0; i < iterations; ++i) {
            lock.AcquireShared();
            int current = value;
            lock.ReleaseShared();

            assert(current >= previous);
            previous = current;
        }
    };

    std::thread w1(writer);
    std::thread r1(reader);
    std::thread w2(writer);
    std::thread r2(reader);

    w1.join();
    r1.join();
    w2.join();
    r2.join();

    assert(value == 2 * iterations);
    std::cout << value << '\n';
}

int main() {
    std::cout << "Fair: ";
    test(RWLock::Mode::Fair);

    std::cout << "ReadersFirst: ";
    test(RWLock::Mode::ReadersFirst);

    std::cout << "WritersFirst: ";
    test(RWLock::Mode::WritersFirst);
}
