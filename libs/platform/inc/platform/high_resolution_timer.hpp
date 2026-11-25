#ifndef TURRET_PLATFORM_HIGH_RESOLUTION_TIMER_HPP
#define TURRET_PLATFORM_HIGH_RESOLUTION_TIMER_HPP

#include <chrono>
#include <memory>
#include <stdexcept>

namespace platform {

class PlatformError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * Sub-millisecond waits on Windows. Satisfies core::DeadlineWaiter.
 * The constructor throws PlatformError
 */
class HighResolutionTimer {
public:
    HighResolutionTimer();

    void wait_until(std::chrono::steady_clock::time_point deadline);

private:
    // HANDLE is void*, kept as such so <windows.h> stays out of this header
    struct HandleDeleter {
        void operator()(void* handle) const noexcept;
    };

    std::unique_ptr<void, HandleDeleter> timer_;
};

}

#endif
