#ifndef TURRET_INPUT_WIN32_HANDLES_HPP
#define TURRET_INPUT_WIN32_HANDLES_HPP

#include <windows.h>

#include <memory>
#include <type_traits>

namespace input::detail {

// throws InputError with GetLastError()
[[noreturn]] void throw_last_error(const char* what);

class WindowClass {
public:
    WindowClass(const wchar_t* name, WNDPROC procedure);
    ~WindowClass();

    WindowClass(const WindowClass&) = delete;
    WindowClass& operator=(const WindowClass&) = delete;

    [[nodiscard]] const wchar_t* name() const noexcept { return name_; }
    [[nodiscard]] HINSTANCE instance() const noexcept { return instance_; }

private:
    HINSTANCE instance_;
    const wchar_t* name_;
};

struct WindowDeleter {
    void operator()(HWND window) const noexcept { DestroyWindow(window); }
};

struct HandleDeleter {
    void operator()(HANDLE handle) const noexcept { CloseHandle(handle); }
};

using UniqueWindow = std::unique_ptr<std::remove_pointer_t<HWND>, WindowDeleter>;
using UniqueHandle = std::unique_ptr<void, HandleDeleter>;

// must be created and destroyed on the thread that pumps its messages
[[nodiscard]] UniqueWindow create_message_window(const WindowClass& window_class);

// manual-reset event, initially not signaled
[[nodiscard]] UniqueHandle create_event();

// not a handle: undone by registering the same usage again with RIDEV_REMOVE
class RawInputRegistration {
public:
    RawInputRegistration(HWND target, USHORT usage_page, USHORT usage, DWORD flags);
    ~RawInputRegistration();

    RawInputRegistration(const RawInputRegistration&) = delete;
    RawInputRegistration& operator=(const RawInputRegistration&) = delete;

private:
    USHORT usage_page_;
    USHORT usage_;
};

}

#endif
