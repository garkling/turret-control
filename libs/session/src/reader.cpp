#include <session/reader.hpp>

#include "codec.hpp"
#include "text.hpp"

#include <exception>
#include <fstream>

namespace session {

namespace {

[[noreturn]] void fail(const std::size_t line, const std::string& what) {
    throw SessionError("line " + std::to_string(line) + ": " + what);
}

}

Session read_session(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw SessionError("can't open session file " + utf8(path));
    }

    Session session;
    std::string text;
    std::size_t number = 0;
    while (std::getline(file, text)) {
        ++number;
        if (!text.empty() && text.back() == '\r') {
            text.pop_back();
        }
        if (text.empty()) {
            continue;
        }
        try {
            const Json json = Json::parse(text);
            if (number == 1) {
                if (json.at("type").get<std::string>() != "session") {
                    fail(number, "not a session file");
                }
                session.version = json.at("version").get<int>();
                session.started = json.at("started").get<std::string>();
                if (session.version != format_version) {
                    fail(number, "unknown version " + std::to_string(session.version));
                }
                continue;
            }
            session.entries.push_back(decode(json));
        } catch (const SessionError&) {
            throw;
        } catch (const std::exception& error) {
            // a recording cut off by a crash ends in half a line
            if (file.peek() == std::ifstream::traits_type::eof() && number > 1) {
                break;
            }
            fail(number, error.what());
        }
    }
    if (number == 0) {
        throw SessionError("empty session file " + utf8(path));
    }
    return session;
}

}
