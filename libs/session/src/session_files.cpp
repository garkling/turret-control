#include <session/session_files.hpp>

#include <algorithm>
#include <string>
#include <system_error>
#include <vector>

namespace session {

std::filesystem::path new_session_file(
    const std::filesystem::path& dir,
    const std::string_view stem,
    const std::size_t keep
) {
    std::filesystem::create_directories(dir);

    std::vector<std::filesystem::path> old;
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(dir, error)) {
        if (entry.is_regular_file(error) && entry.path().extension() == ".jsonl") {
            old.push_back(entry.path());
        }
    }
    std::sort(old.begin(), old.end());
    const std::size_t room = keep > 0 ? keep - 1 : 0;
    for (std::size_t i = 0; i + room < old.size(); ++i) {
        std::filesystem::remove(old[i], error);
    }

    std::filesystem::path path = dir / (std::string(stem) + ".jsonl");
    for (int n = 2; std::filesystem::exists(path, error); ++n) {
        path = dir / (std::string(stem) + "_" + std::to_string(n) + ".jsonl");
    }
    return path;
}

}
