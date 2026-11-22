#include <input/raw_input_source.hpp>

#include <gtest/gtest.h>

#include <stdexcept>

TEST(RawInputSource, Restart) {
    input::EventQueue queue(input::default_queue_capacity);
    input::RawInputSource source;
    source.start(queue);
    source.stop();
    source.start(queue);
    source.stop();
    source.stop();
}

TEST(RawInputSource, DoubleStart) {
    input::EventQueue queue(input::default_queue_capacity);
    input::RawInputSource source;
    source.start(queue);
    EXPECT_THROW(source.start(queue), std::logic_error);
}
