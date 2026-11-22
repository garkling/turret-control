#include <windows.h>

#include <input/raw_input_source.hpp>

#include <spdlog/spdlog.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <thread>
#include <unordered_map>
#include <variant>

namespace {

using namespace std::chrono_literals;

constexpr auto drain_period = 10ms;
constexpr auto stats_period = 1s;

std::atomic<bool> g_running{true};

struct DeviceStats {
    std::uint64_t moves = 0;
    long long dx = 0;
    long long dy = 0;
};

template <typename... F>
struct Overloaded : F... {
    using F::operator()...;
};

const char* to_string(input::MouseButton button) {
    switch (button) {
    case input::MouseButton::Left:
        return "left";
    case input::MouseButton::Right:
        return "right";
    case input::MouseButton::Middle:
        return "middle";
    case input::MouseButton::X1:
        return "x1";
    case input::MouseButton::X2:
        return "x2";
    }
    return "?";
}

BOOL WINAPI on_console_ctrl(DWORD) {
    g_running = false;
    return TRUE;
}

}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCtrlHandler(on_console_ctrl, TRUE);

    input::EventQueue queue(input::default_queue_capacity);
    input::RawInputSource source;
    try {
        source.start(queue);
    } catch (const input::InputError& error) {
        spdlog::critical("{}", error.what());
        return 1;
    }

    for (const auto& device : source.devices()) {
        spdlog::info("mouse {:#x}: {}", device.id, device.name);
    }
    spdlog::info("listening to raw mouse input, ctrl+c to exit");

    std::unordered_map<std::uint64_t, DeviceStats> stats;
    std::uint64_t dropped_reported = 0;
    auto next_stats = input::Clock::now() + stats_period;

    while (g_running) {
        input::drain(queue, [&](const input::Event& event) {
            std::visit(Overloaded{
                           [&](const input::Move& move) {
                               auto& device = stats[event.device];
                               ++device.moves;
                               device.dx += move.dx;
                               device.dy += move.dy;
                           },
                           [&](const input::Button& button) {
                               spdlog::info("{:#x}: {} {}", event.device, to_string(button.button),
                                            button.pressed ? "down" : "up");
                           },
                           [&](const input::Wheel& wheel) {
                               spdlog::info("{:#x}: wheel {}", event.device, wheel.delta);
                           },
                       },
                       event.data);
        });

        if (input::Clock::now() >= next_stats) {
            next_stats += stats_period;
            for (auto& [device, device_stats] : stats) {
                if (device_stats.moves != 0) {
                    spdlog::info("{:#x}: {} moves/s, dx {}, dy {}", device, device_stats.moves, device_stats.dx,
                                 device_stats.dy);
                }
                device_stats = {};
            }
            if (const auto dropped = source.dropped(); dropped != dropped_reported) {
                spdlog::warn("dropped {} events in total", dropped);
                dropped_reported = dropped;
            }
        }

        std::this_thread::sleep_for(drain_period);
    }

    source.stop();
    spdlog::info("stopped");
    return 0;
}
