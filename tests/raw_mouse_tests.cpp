#include <raw_mouse.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <variant>
#include <vector>

namespace {

using input::Button;
using input::MouseButton;
using input::Move;
using input::Wheel;

constexpr std::uint64_t mouse_a = 1;
constexpr std::uint64_t mouse_b = 2;
const input::Clock::time_point stamp{};

RAWMOUSE relative(LONG dx, LONG dy) {
    RAWMOUSE mouse{};
    mouse.usFlags = MOUSE_MOVE_RELATIVE;
    mouse.lLastX = dx;
    mouse.lLastY = dy;
    return mouse;
}

RAWMOUSE absolute(LONG x, LONG y) {
    RAWMOUSE mouse{};
    mouse.usFlags = MOUSE_MOVE_ABSOLUTE;
    mouse.lLastX = x;
    mouse.lLastY = y;
    return mouse;
}

RAWMOUSE buttons(USHORT flags) {
    RAWMOUSE mouse{};
    mouse.usButtonFlags = flags;
    return mouse;
}

RAWMOUSE wheel(SHORT delta) {
    RAWMOUSE mouse{};
    mouse.usButtonFlags = RI_MOUSE_WHEEL;
    mouse.usButtonData = static_cast<USHORT>(delta);
    return mouse;
}

class RawMouse : public ::testing::Test {
protected:
    void decode(const RAWMOUSE& mouse, std::uint64_t device = mouse_a) { decoder.decode(device, mouse, stamp, out); }

    input::detail::RawMouseDecoder decoder;
    std::vector<input::Event> out;
};

}

TEST_F(RawMouse, RelativeMove) {
    decode(relative(5, -3));
    ASSERT_EQ(out.size(), 1u);
    EXPECT_EQ(out[0].device, mouse_a);
    EXPECT_EQ(std::get<Move>(out[0].data), (Move{5, -3}));
}

TEST_F(RawMouse, FirstAbsoluteMove) {
    decode(absolute(100, 200));
    EXPECT_TRUE(out.empty());
    EXPECT_TRUE(decoder.saw_absolute());
}

TEST_F(RawMouse, AbsoluteMove) {
    decode(absolute(100, 200));
    decode(absolute(130, 150));
    ASSERT_EQ(out.size(), 1u);
    EXPECT_EQ(std::get<Move>(out[0].data), (Move{30, -50}));
}

TEST_F(RawMouse, MultipleButtons) {
    decode(buttons(RI_MOUSE_LEFT_BUTTON_DOWN | RI_MOUSE_RIGHT_BUTTON_UP));
    ASSERT_EQ(out.size(), 2u);
    EXPECT_EQ(std::get<Button>(out[0].data), (Button{MouseButton::Left, true}));
    EXPECT_EQ(std::get<Button>(out[1].data), (Button{MouseButton::Right, false}));
}

TEST_F(RawMouse, NegativeWheel) {
    decode(wheel(-120));
    ASSERT_EQ(out.size(), 1u);
    EXPECT_EQ(std::get<Wheel>(out[0].data), (Wheel{-120}));
}

TEST_F(RawMouse, MergeMoves) {
    decode(relative(1, 2));
    decode(relative(3, 4));
    ASSERT_EQ(out.size(), 1u);
    EXPECT_EQ(std::get<Move>(out[0].data), (Move{4, 6}));
}

TEST_F(RawMouse, ButtonBreaksMerge) {
    decode(relative(1, 0));
    decode(buttons(RI_MOUSE_LEFT_BUTTON_DOWN));
    decode(relative(2, 0));
    ASSERT_EQ(out.size(), 3u);
    EXPECT_EQ(std::get<Move>(out[0].data), (Move{1, 0}));
    EXPECT_EQ(std::get<Button>(out[1].data), (Button{MouseButton::Left, true}));
    EXPECT_EQ(std::get<Move>(out[2].data), (Move{2, 0}));
}

TEST_F(RawMouse, DevicesNotMerged) {
    decode(relative(1, 0), mouse_a);
    decode(relative(2, 0), mouse_b);
    ASSERT_EQ(out.size(), 2u);
    EXPECT_EQ(out[0].device, mouse_a);
    EXPECT_EQ(out[1].device, mouse_b);
}
