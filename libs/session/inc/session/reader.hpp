#ifndef TURRET_SESSION_READER_HPP
#define TURRET_SESSION_READER_HPP

#include <session/record.hpp>

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

namespace session {

class SessionError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct Session {
    int version = 0;
    // UTC wall-clock time the recording started, ISO 8601
    std::string started;
    std::vector<Entry> entries;
};

/**
 * Reads a whole session file. Throws SessionError with the line number on a
 * malformed line or an unknown version. A broken last line is dropped instead:
 * that is where a recording stops when the app is killed
 */
[[nodiscard]] Session read_session(const std::filesystem::path& path);

}

#endif
