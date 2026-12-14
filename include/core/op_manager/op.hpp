#pragma once

#include <vector>
#include <span>

#include "memory/allocation/allocation.hpp"
#include "common/uuid.hpp"

namespace mash::vk {
    class Op {
        typedef size_t ResHandle; // purely temporary

        struct ResourceDependency {
            ResHandle handle;
            bool write;
        };

        Op() = default;
        Op(std::span<ResourceDependency> resources, std::span<ResHandle> dependencies);

        private:
            std::vector<ResHandle/*ditto*/> dependencies;

            std::vector<ResHandle/*replace with specialized type*/> resources;
            // a bitfield corresponding 1:1 to resources, where each bit determines whether
            // the resources are only going to be read from or also written from
            std::vector<bool> rwField;
    };
}