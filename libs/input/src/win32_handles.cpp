#include "win32_handles.hpp"

#include <input/source.hpp>

#include <string>

namespace input::detail {

void throw_last_error(const char* what) {
    throw InputError(std::string(what) + " failed, error " + std::to_string(GetLastError()));
}

WindowClass::WindowClass(const wchar_t* name, WNDPROC procedure)
    : instance_(GetModuleHandleW(nullptr)), name_(name) {
    WNDCLASSEXW window_class{};
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = procedure;
    window_class.hInstance = instance_;
    window_class.lpszClassName = name_;
    if (RegisterClassExW(&window_class) == 0) {
        throw_last_error("RegisterClassExW");
    }
}

WindowClass::~WindowClass() {
    UnregisterClassW(name_, instance_);
}

UniqueWindow create_message_window(const WindowClass& window_class) {
    UniqueWindow window(CreateWindowExW(0, window_class.name(), L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr,
                                        window_class.instance(), nullptr));
    if (!window) {
        throw_last_error("CreateWindowExW");
    }
    return window;
}

UniqueHandle create_event() {
    UniqueHandle event(CreateEventW(nullptr, TRUE, FALSE, nullptr));
    if (!event) {
        throw_last_error("CreateEventW");
    }
    return event;
}

RawInputRegistration::RawInputRegistration(HWND target, USHORT usage_page, USHORT usage, DWORD flags)
    : usage_page_(usage_page), usage_(usage) {
    RAWINPUTDEVICE device{};
    device.usUsagePage = usage_page_;
    device.usUsage = usage_;
    device.dwFlags = flags;
    device.hwndTarget = target;
    if (RegisterRawInputDevices(&device, 1, sizeof(device)) == FALSE) {
        throw_last_error("RegisterRawInputDevices");
    }
}

RawInputRegistration::~RawInputRegistration() {
    RAWINPUTDEVICE device{};
    device.usUsagePage = usage_page_;
    device.usUsage = usage_;
    device.dwFlags = RIDEV_REMOVE;
    device.hwndTarget = nullptr;
    RegisterRawInputDevices(&device, 1, sizeof(device));
}

}
