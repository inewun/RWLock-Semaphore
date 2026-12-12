// Три бинарных семафора с FIFO-очередью по алгоритму Ticket Lock.
// Два семафора управляют доступом к ресурсу и очерёдностью входа потоков.
// Третий заменяет std::mutex, поскольку также обеспечивает взаимное исключение при работе со счётчиками.

#pragma once

#include "semaphore.h"
#include <cstddef>

class RWLock {
public:
    enum class Mode {
        Fair,
        ReadersFirst,
        WritersFirst
    };

    explicit RWLock(Mode mode = Mode::Fair) : mode_(mode) {}

    void AcquireShared() {
        if (mode_ == Mode::Fair) {
            gate_.acquire();
        }

        mutex_.acquire();

        while (writers_ > 0) {
            mutex_.release();

            gate_.acquire();
            gate_.release();

            mutex_.acquire();
        }

        if (++readers_ == 1) {
            resource_.acquire();
        }

        mutex_.release();

        if (mode_ == Mode::Fair) {
            gate_.release();
        }
    }

    void ReleaseShared() {
        mutex_.acquire();

        if (--readers_ == 0) {
            resource_.release();
        }

        mutex_.release();
    }

    void AcquireExclusive() {
        switch (mode_) {
            case Mode::Fair: {
                gate_.acquire();
                resource_.acquire();
                gate_.release();
                break;
            }

            case Mode::ReadersFirst: {
                resource_.acquire();
                break;
            }

            case Mode::WritersFirst: {
                mutex_.acquire();

                if (++writers_ == 1) {
                    gate_.acquire();
                }

                mutex_.release();
                resource_.acquire();
                break;
            }
        }
    }

    void ReleaseExclusive() {
        resource_.release();

        if (mode_ == Mode::WritersFirst) {
            mutex_.acquire();

            if (--writers_ == 0) {
                gate_.release();
            }

            mutex_.release();
        }
    }

private:
    const Mode mode_;

    Semaphore resource_; // Управляет доступом к общему ресурсу
    Semaphore mutex_;    // Выполняет роль mutex для защиты счётчиков
    Semaphore gate_;     // Регулирует очерёдность доступа потоков

    std::size_t readers_ = 0;
    std::size_t writers_ = 0;
};
