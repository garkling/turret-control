#include <input/raw_input_source.hpp>

#include "raw_mouse.hpp"
#include "win32_handles.hpp"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cwchar>
#include <exception>
#include <future>
#include <limits>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>

namespace input {

namespace {

constexpr USHORT usage_page_generic = 0x01;
constexpr USHORT usage_mouse = 0x02;
constexpr auto window_class_name = L"turret_raw_input";
constexpr std::size_t min_buffer_bytes = 64 * 1024;
constexpr std::size_t max_buffer_bytes = 1024 * 1024;
constexpr auto drop_log_period = std::chrono::seconds(1);

std::uint64_t device_id(HANDLE device) noexcept {
    return reinterpret_cast<std::uintptr_t>(device);
}

// same as NEXTRAWINPUTBLOCK, which needs QWORD hidden by WIN32_LEAN_AND_MEAN
const RAWINPUT* next_block(const RAWINPUT* record) noexcept {
    constexpr std::uintptr_t align = sizeof(std::uint64_t) - 1;
    const auto next = reinterpret_cast<std::uintptr_t>(record) + record->header.dwSize;
    return reinterpret_cast<const RAWINPUT*>((next + align) & ~align);
}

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

// device path with VID/PID, e.g. \\?\HID#VID_046D&PID_C08B...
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

}

struct RawInputSource::Impl {
    detail::UniqueHandle stop_event = detail::create_event();
    std::jthread thread;
    std::atomic<std::uint64_t> dropped{0};

    mutable std::mutex devices_mutex;
    std::vector<DeviceInfo> devices;

    // owned by the input thread while it runs
    EventQueue* queue = nullptr;
    detail::RawMouseDecoder decoder;
    std::vector<Event> batch;
    std::vector<std::uint64_t> buffer;  // 8-byte aligned, as RAWINPUT blocks require
    std::uint64_t dropped_count = 0;
    std::uint64_t dropped_logged = 0;
    Clock::time_point last_drop_log{};
    bool absolute_logged = false;

    void run(std::promise<void> ready) noexcept;
    void loop();
    void read_buffer();
    void publish_batch();
    void dispatch_non_input_messages();
    void enumerate_devices();
    void add_device(HANDLE device, bool log);
    void remove_device(HANDLE device);

    static LRESULT CALLBACK window_procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
};

RawInputSource::RawInputSource() : impl_(std::make_unique<Impl>()) {}

RawInputSource::~RawInputSource() {
    stop();
}

void RawInputSource::start(EventQueue& out) {
    if (impl_->thread.joinable()) {
        throw std::logic_error("RawInputSource is already running");
    }
    impl_->queue = &out;
    impl_->decoder = {};

    std::promise<void> ready;
    auto started = ready.get_future();
    impl_->thread = std::jthread(
        [impl = impl_.get(), ready = std::move(ready)]() mutable {
        impl->run(std::move(ready));
    });
    try {
        started.get();
    } catch (...) {
        impl_->thread.join();
        throw;
    }
}

void RawInputSource::stop() noexcept {
    if (!impl_->thread.joinable()) {
        return;
    }
    SetEvent(impl_->stop_event.get());
    impl_->thread.join();
    ResetEvent(impl_->stop_event.get());
}

std::vector<DeviceInfo> RawInputSource::devices() const {
    const std::scoped_lock lock(impl_->devices_mutex);
    return impl_->devices;
}

std::uint64_t RawInputSource::dropped() const noexcept {
    return impl_->dropped.load(std::memory_order_relaxed);
}

void RawInputSource::Impl::run(std::promise<void> ready) noexcept {
    // reverse order of destruction matters: registration, then window, then class
    std::optional<detail::WindowClass> window_class;
    detail::UniqueWindow window;
    std::optional<detail::RawInputRegistration> registration;
    try {
        window_class.emplace(window_class_name, &Impl::window_procedure);
        window = detail::create_message_window(*window_class);
        SetWindowLongPtrW(window.get(), GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        registration.emplace(window.get(), usage_page_generic, usage_mouse, RIDEV_INPUTSINK | RIDEV_DEVNOTIFY);

        UINT min_size = 0;
        GetRawInputBuffer(nullptr, &min_size, sizeof(RAWINPUTHEADER));
        const std::size_t bytes = std::max<std::size_t>(min_buffer_bytes, std::size_t{min_size} * 16);
        buffer.resize(bytes / sizeof(std::uint64_t));

        enumerate_devices();
    } catch (...) {
        ready.set_exception(std::current_exception());
        return;
    }
    ready.set_value();

    try {
        loop();
    } catch (const std::exception& error) {
        spdlog::critical("raw input thread stopped: {}", error.what());
    }
}

void RawInputSource::Impl::loop() {
    const HANDLE handles[] = {stop_event.get()};
    for (;;) {
        // without MWMO_INPUTAVAILABLE this wakes only on input that is new since the last check
        const DWORD result = MsgWaitForMultipleObjects(1, handles, FALSE, INFINITE, QS_ALLINPUT);
        if (result == WAIT_OBJECT_0) {
            return;
        }
        if (result != WAIT_OBJECT_0 + 1) {
            spdlog::error("MsgWaitForMultipleObjects failed, error {}", GetLastError());
            return;
        }
        GetQueueStatus(QS_ALLINPUT);
        read_buffer();
        publish_batch();
        dispatch_non_input_messages();
    }
}

void RawInputSource::Impl::read_buffer() {
    const auto stamp = Clock::now();
    for (;;) {
        auto size = static_cast<UINT>(buffer.size() * sizeof(std::uint64_t));
        auto* data = reinterpret_cast<RAWINPUT*>(buffer.data());
        const UINT count = GetRawInputBuffer(data, &size, sizeof(RAWINPUTHEADER));
        if (count == static_cast<UINT>(-1)) {
            const DWORD error = GetLastError();
            const std::size_t bytes = buffer.size() * sizeof(std::uint64_t);
            if (error == ERROR_INSUFFICIENT_BUFFER && bytes < max_buffer_bytes) {
                buffer.resize(buffer.size() * 2);
                continue;
            }
            spdlog::error("GetRawInputBuffer failed, error {}", error);
            return;
        }
        if (count == 0) {
            return;
        }

        const RAWINPUT* record = data;
        for (UINT i = 0; i < count; ++i) {
            if (record->header.dwType == RIM_TYPEMOUSE) {
                decoder.decode(device_id(record->header.hDevice), record->data.mouse, stamp, batch);
            }
            record = next_block(record);
        }
    }
}

void RawInputSource::Impl::publish_batch() {
    for (auto& event : batch) {
        push_or_drop(*queue, std::move(event), dropped_count);
    }
    batch.clear();
    dropped.store(dropped_count, std::memory_order_relaxed);

    if (dropped_count != dropped_logged) {
        const auto now = Clock::now();
        if (now - last_drop_log >= drop_log_period) {
            spdlog::warn("input queue full, {} events dropped so far", dropped_count);
            dropped_logged = dropped_count;
            last_drop_log = now;
        }
    }
    if (!absolute_logged && decoder.saw_absolute()) {
        spdlog::warn("mouse sends absolute coordinates, using their differences");
        absolute_logged = true;
    }
}

void RawInputSource::Impl::dispatch_non_input_messages() {
    // WM_INPUT stays out: its data is read by GetRawInputBuffer, and
    // DefWindowProc on it could release data that wasn't read yet
    MSG message{};
    while (
        PeekMessageW(&message, nullptr, 0, WM_INPUT - 1, PM_REMOVE) ||
        PeekMessageW(&message, nullptr, WM_INPUT + 1, std::numeric_limits<UINT>::max(), PM_REMOVE)
    ) {
        DispatchMessageW(&message);
    }
}

void RawInputSource::Impl::enumerate_devices() {
    UINT count = 0;
    if (GetRawInputDeviceList(nullptr, &count, sizeof(RAWINPUTDEVICELIST)) != 0) {
        return;
    }
    std::vector<RAWINPUTDEVICELIST> list(count);
    const UINT listed = GetRawInputDeviceList(list.data(), &count, sizeof(RAWINPUTDEVICELIST));
    if (listed == static_cast<UINT>(-1)) {      // error: -1
        spdlog::warn("GetRawInputDeviceList failed, error {}", GetLastError());
        return;
    }
    list.resize(listed);
    for (const auto& entry : list) {
        if (entry.dwType == RIM_TYPEMOUSE) {
            add_device(entry.hDevice, false);
        }
    }
}

void RawInputSource::Impl::add_device(HANDLE device, bool log) {
    DeviceInfo info{device_id(device), device_name(device)};
    {
        const std::scoped_lock lock(devices_mutex);
        const auto known = std::ranges::any_of(devices, [&](const DeviceInfo& d) { return d.id == info.id; });
        if (known) {
            return;
        }
        devices.push_back(info);
    }
    if (log) {
        spdlog::info("mouse connected {:#x}: {}", info.id, info.name);
    }
}

void RawInputSource::Impl::remove_device(HANDLE device) {
    const auto id = device_id(device);
    {
        const std::scoped_lock lock(devices_mutex);
        std::erase_if(devices, [id](const DeviceInfo& d) { return d.id == id; });
    }
    decoder.forget(id);
    spdlog::info("mouse disconnected {:#x}", id);
}

LRESULT CALLBACK RawInputSource::Impl::window_procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_INPUT_DEVICE_CHANGE) {
        auto* impl = reinterpret_cast<Impl*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        if (impl == nullptr) {
            return 0;
        }
        // exceptions must not cross the Win32 callback
        try {
            const auto device = reinterpret_cast<HANDLE>(lparam);
            if (wparam == GIDC_ARRIVAL) {
                impl->add_device(device, true);
            } else if (wparam == GIDC_REMOVAL) {
                impl->remove_device(device);
            }
        } catch (const std::exception& error) {
            spdlog::error("device change: {}", error.what());
        }
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

}
