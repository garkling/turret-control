#include <windows.h>

#include <spdlog/spdlog.h>

#include <cstddef>
#include <cstdint>
#include <cwchar>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

constexpr UINT_PTR stats_timer_id = 1;
constexpr UINT stats_period_ms = 1000;

struct DeviceStats {
    std::uint64_t events = 0;
    long long dx = 0;
    long long dy = 0;
};

std::unordered_map<HANDLE, DeviceStats> g_stats;
DWORD g_main_thread = 0;

std::string to_utf8(const std::wstring& wide) {
    if (wide.empty()) {
        return {};
    }
    const int length = static_cast<int>(wide.size());
    const int size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), length, nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), length, out.data(), size, nullptr, nullptr);
    return out;
}

std::string device_name(HANDLE device) {
    UINT size = 0;
    if (GetRawInputDeviceInfoW(device, RIDI_DEVICENAME, nullptr, &size) != 0 || size == 0) {
        return "<unknown>";
    }
    std::wstring name(size, L'\0');
    if (GetRawInputDeviceInfoW(device, RIDI_DEVICENAME, name.data(), &size) == static_cast<UINT>(-1)) {
        return "<unknown>";
    }
    name.resize(std::wcslen(name.c_str()));
    return to_utf8(name);
}

void log_buttons(HANDLE device, USHORT flags) {
    struct Flag {
        USHORT bit;
        const char* name;
    };
    static constexpr Flag table[] = {
        {RI_MOUSE_LEFT_BUTTON_DOWN, "left down"},     {RI_MOUSE_LEFT_BUTTON_UP, "left up"},
        {RI_MOUSE_RIGHT_BUTTON_DOWN, "right down"},   {RI_MOUSE_RIGHT_BUTTON_UP, "right up"},
        {RI_MOUSE_MIDDLE_BUTTON_DOWN, "middle down"}, {RI_MOUSE_MIDDLE_BUTTON_UP, "middle up"},
        {RI_MOUSE_BUTTON_4_DOWN, "x1 down"},          {RI_MOUSE_BUTTON_4_UP, "x1 up"},
        {RI_MOUSE_BUTTON_5_DOWN, "x2 down"},          {RI_MOUSE_BUTTON_5_UP, "x2 up"},
    };
    for (const auto& flag : table) {
        if ((flags & flag.bit) != 0) {
            spdlog::info("{}: {}", static_cast<void*>(device), flag.name);
        }
    }
}

void handle_input(HRAWINPUT handle) {
    UINT size = 0;
    GetRawInputData(handle, RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER));
    std::vector<std::byte> buffer(size);
    if (GetRawInputData(handle, RID_INPUT, buffer.data(), &size, sizeof(RAWINPUTHEADER)) != size) {
        return;
    }

    const auto* input = reinterpret_cast<const RAWINPUT*>(buffer.data());
    if (input->header.dwType != RIM_TYPEMOUSE) {
        return;
    }

    const HANDLE device = input->header.hDevice;
    const RAWMOUSE& mouse = input->data.mouse;

    auto [it, inserted] = g_stats.try_emplace(device);
    if (inserted) {
        spdlog::info("new mouse {}: {}", static_cast<void*>(device), device_name(device));
    }

    DeviceStats& stats = it->second;
    ++stats.events;
    if ((mouse.usFlags & MOUSE_MOVE_ABSOLUTE) != 0) {
        spdlog::debug("{}: absolute {} {}", static_cast<void*>(device), mouse.lLastX, mouse.lLastY);
    } else {
        stats.dx += mouse.lLastX;
        stats.dy += mouse.lLastY;
    }

    if ((mouse.usButtonFlags & RI_MOUSE_WHEEL) != 0) {
        spdlog::info("{}: wheel {}", static_cast<void*>(device), static_cast<SHORT>(mouse.usButtonData));
    }
    log_buttons(device, mouse.usButtonFlags);
}

void print_stats() {
    for (auto& [device, stats] : g_stats) {
        if (stats.events == 0) {
            continue;
        }
        spdlog::info("{}: {} events/s, dx {}, dy {}", static_cast<void*>(device), stats.events, stats.dx, stats.dy);
        stats = {};
    }
}

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_INPUT:
        handle_input(reinterpret_cast<HRAWINPUT>(lparam));
        break;  // DefWindowProc must still run to release the input
    case WM_INPUT_DEVICE_CHANGE:
        if (wparam == GIDC_ARRIVAL) {
            spdlog::info("mouse connected: {}", device_name(reinterpret_cast<HANDLE>(lparam)));
        } else {
            spdlog::info("mouse disconnected: {}", reinterpret_cast<void*>(lparam));
        }
        return 0;
    case WM_TIMER:
        if (wparam == stats_timer_id) {
            print_stats();
            return 0;
        }
        break;
    default:
        break;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

BOOL WINAPI on_console_ctrl(DWORD) {
    PostThreadMessageW(g_main_thread, WM_QUIT, 0, 0);
    return TRUE;
}

}

int main() {
    g_main_thread = GetCurrentThreadId();
    SetConsoleOutputCP(CP_UTF8);

    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.lpszClassName = L"turret_input_probe";
    if (RegisterClassExW(&window_class) == 0) {
        spdlog::critical("RegisterClassExW failed: {}", GetLastError());
        return 1;
    }

    HWND window = CreateWindowExW(0, window_class.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr,
                                  instance, nullptr);
    if (window == nullptr) {
        spdlog::critical("CreateWindowExW failed: {}", GetLastError());
        return 1;
    }

    RAWINPUTDEVICE device{};
    device.usUsagePage = 0x01;
    device.usUsage = 0x02;
    device.dwFlags = RIDEV_INPUTSINK | RIDEV_DEVNOTIFY;
    device.hwndTarget = window;
    if (RegisterRawInputDevices(&device, 1, sizeof(device)) == FALSE) {
        spdlog::critical("RegisterRawInputDevices failed: {}", GetLastError());
        return 1;
    }

    SetTimer(window, stats_timer_id, stats_period_ms, nullptr);
    SetConsoleCtrlHandler(on_console_ctrl, TRUE);
    spdlog::info("listening to raw mouse input, ctrl+c to exit");

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    KillTimer(window, stats_timer_id);
    DestroyWindow(window);
    return 0;
}
