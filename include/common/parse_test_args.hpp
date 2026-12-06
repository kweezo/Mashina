#pragma once

#include "common/log.hpp"

namespace mash::test {
    // quick and dirty way to disable printing to avoid polutting the output
    // when running tests
    void parseArgs(int argc, char** argv) {
        for (int i = 1; i < argc; i++) {
            if (static_cast<std::string>(argv[i]) == "--silent") {
                LOG_ENABLED = false;
            }
        }
    }
}