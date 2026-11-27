#ifndef TURRET_SESSION_TEXT_HPP
#define TURRET_SESSION_TEXT_HPP

#include <filesystem>
#include <string>

namespace session {

// path.string() throws on characters outside the ANSI code page, the UTF-8 form doesn't
inline std::string utf8(const std::filesystem::path& path) {
    const std::u8string text = path.u8string();
    return {text.begin(), text.end()};
}

}

#endif
