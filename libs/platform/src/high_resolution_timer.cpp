#include <platform/high_resolution_timer.hpp>

#include <windows.h>

#include <string>

namespace platform {

namespace {

using Ticks100ns = std::chrono::duration<long long, std::ratio<1, 10'000'000>>;

[[noreturn]] void throw_last_error(const char* what) {
    throw PlatformError(std::string(what) + " failed, error " + std::to_string(GetLastError()));
}

}

void HighResolutionTimer::HandleDeleter::operator()(void* handle) const noexcept {
    CloseHandle(handle);
}

HighResolutionTimer::HighResolutionTimer()
    : timer_(CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS)) {
    if (!timer_) {
        throw_last_error("CreateWaitableTimerExW");
    }
}

void HighResolutionTimer::wait_until(std::chrono::steady_clock::time_point deadline) {
    // relative due time
    const auto remaining = std::chrono::ceil<Ticks100ns>(deadline - std::chrono::steady_clock::now());
    if (remaining.count() <= 0) {
        return;
    }
    LARGE_INTEGER due{};
    due.QuadPart = -remaining.count();
    if (SetWaitableTimer(timer_.get(), &due, 0, nullptr, nullptr, FALSE) == FALSE) {
        throw_last_error("SetWaitableTimer");
    }
    WaitForSingleObject(timer_.get(), INFINITE);
}

}
