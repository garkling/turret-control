#ifndef TURRET_SESSION_SESSION_FILES_HPP
#define TURRET_SESSION_SESSION_FILES_HPP

#include <cstddef>
#include <filesystem>
#include <string_view>

namespace session {

/**
 * Path for a new session file <stem>.jsonl in dir (or <stem>_2.jsonl and so on
 * if that name is taken). Creates dir and deletes the oldest *.jsonl files there
 * so that with the new one at most keep are left;
 * names that start with the date sort oldest first.
 */
[[nodiscard]] std::filesystem::path new_session_file(
    const std::filesystem::path& dir,
    std::string_view stem,
    std::size_t keep
);

}

#endif
