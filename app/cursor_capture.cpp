#include "cursor_capture.hpp"

#include <QGuiApplication>
#include <QWindow>

#include <windows.h>

#include <cmath>

CursorCapture::~CursorCapture() {
    release();
}

void CursorCapture::lock(const QWindow& window, const QPointF point) {
    // Qt works in logical pixels, Win32 in physical ones
    const qreal ratio = window.devicePixelRatio();
    POINT pin{std::lround(point.x() * ratio), std::lround(point.y() * ratio)};
    const auto hwnd = reinterpret_cast<HWND>(window.winId());
    ClientToScreen(hwnd, &pin);

    SetCursorPos(pin.x, pin.y);
    const RECT clip{pin.x, pin.y, pin.x + 1, pin.y + 1};
    ClipCursor(&clip);

    if (!locked_) {
        QGuiApplication::setOverrideCursor(Qt::BlankCursor);
        locked_ = true;
    }
}

void CursorCapture::release() noexcept {
    if (!locked_) {
        return;
    }
    ClipCursor(nullptr);
    QGuiApplication::restoreOverrideCursor();
    locked_ = false;
}
