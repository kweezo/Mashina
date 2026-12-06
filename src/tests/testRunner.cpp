#include <string_view>
#include <filesystem>

#include <sys/wait.h>

#include "common/log.hpp"

constexpr std::string_view ANSI_COLOR_GREEN = "\x1b[32m";
constexpr std::string_view ANSI_COLOR_CYAN = "\x1b[36m";
constexpr std::string_view ANSI_COLOR_RESET = "\x1b[0m";

void executeTest(const std::filesystem::path& dir) {
    mash::log_info("Running test file: {} {} {}", ANSI_COLOR_CYAN, static_cast<std::string>(dir.filename()), ANSI_COLOR_RESET);

    auto start = std::chrono::system_clock::now();
    // Run the test and get it's result
    pid_t status = std::system((static_cast<std::string>(dir) + " --silent").c_str());
    auto end = std::chrono::system_clock::now();

    std::chrono::duration<double> elapsed_seconds = end-start;

    if (WIFEXITED(status)) {
        if (!WEXITSTATUS(status)) {
            // test pass
            // devilish contatenation
            mash::log_generic("{} {}{}", ANSI_COLOR_GREEN + static_cast<std::string>("[PASS]") + ANSI_COLOR_RESET
            + " Test ran successfully in", elapsed_seconds.count(), "s");
        } else {
            mash::log_err("Test failed");
        }
    } else if (WCOREDUMP(status)) {
        // test fail catastrophic(obviously)
        mash::log_err("Test failed with core dump");
    } else if (WIFSIGNALED(status)) {
        // test fail not great not catastrophic
        mash::log_err("Test failed with signal {}", std::to_string(WTERMSIG(status)));
    } else {
        mash::log_err("Test failed for unknown reasons");
    }
}

int main(int argc, char** argv) {
    std::string testsPath = ".";

    if (argc > 1) {
        testsPath = argv[1];
    }

    for (const std::filesystem::directory_entry& entry : std::filesystem::recursive_directory_iterator(testsPath)) {
        if (entry.is_regular_file() && entry.path().filename() != std::filesystem::path(argv[0]).filename()) {
            executeTest(entry.path());
        }
    }
}