include(FetchContent)

FetchContent_Declare(
    spdlog
    URL https://github.com/gabime/spdlog/archive/refs/tags/v1.15.3.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(spdlog)

# session files (JSON Lines); the release tarball holds only the library, without its tests
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(nlohmann_json)

# input -> control queue; v1.1 is the stable line, v2.0 is too fresh.
# Header-only: its own CMakeLists is skipped (it trips CMake deprecation warnings)
FetchContent_Declare(
    SPSCQueue
    URL https://github.com/rigtorp/SPSCQueue/archive/refs/tags/v1.1.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR no-cmake
)
FetchContent_MakeAvailable(SPSCQueue)
add_library(SPSCQueue INTERFACE)
add_library(SPSCQueue::SPSCQueue ALIAS SPSCQueue)
target_include_directories(SPSCQueue SYSTEM INTERFACE ${spscqueue_SOURCE_DIR}/include)

if(TURRET_BUILD_TESTS)
    # same CRT as the rest of the project, otherwise MSVC fails to link
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(googletest)
endif()
