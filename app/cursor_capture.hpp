#ifndef TURRET_APP_CURSOR_CAPTURE_HPP
#define TURRET_APP_CURSOR_CAPTURE_HPP

#include <QPointF>

class QWindow;

/**
 * While the mouse drives the turret, the cursor is hidden and pinned to one point
 * of the window, so clicks land on the viewport and never reach another control
 * or application. Raw Input still sees every move
 */
class CursorCapture {
public:
    CursorCapture() = default;
    ~CursorCapture();

    CursorCapture(const CursorCapture&) = delete;
    CursorCapture& operator=(const CursorCapture&) = delete;

    // point is in the window's logical coordinates
    void lock(const QWindow& window, QPointF point);
    void release() noexcept;

    [[nodiscard]] bool locked() const noexcept {
        return locked_;
    }

private:
    bool locked_ = false;
};

#endif
