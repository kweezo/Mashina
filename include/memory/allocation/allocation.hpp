#pragma once

#include <new>
#include <span>
#include <optional>
#include <print>

#include "memory/allocator/allocator.hpp"
#include "common/enum_flags.h"
#include "common/error.h"

namespace mash::vk {
    class Allocation {
        friend class AllocationLoader;

        public:

            /* The options respresent:
            * IMMEDIATE: Make the buffer available ASAP
            * NORMAL: Wait a bit for other buffers so they can be batched together (1 frame?)
            * LAZY: lazy, but immediately loaded on request without batching
            * Note that if the buffer is host visible this doesn't do anything
            */
            enum class Priority {
                IMMEDIATE,
                NORMAL,
                LAZY
            };

            //This is a bit messy and bit mixed up,
            // it could be 2 enums but to an outside user its all the same
            // but 
            enum class Flags : uint32_t {
                HOST_LOCAL = 0b1,
                HOST_VISIBLE = 0b10,
                SEQ_WRITE = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
                RANDOM_ACCESS = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
            };

            template<class T>
            struct CreateInfo {
                Priority priority;

                Flags memType;

                std::span<uint8_t> data;
                std::span<uint32_t> queueFamilyIndices;

                using parent = T;
            };

            union RawHandle {
                VkBuffer buffer;
                VkImage image;
            };

            enum class Type {
                BUFFER,
                IMAGE
            };

            Allocation() = default;

            Allocation(Allocation&) = delete;
            Allocation(Allocation&&);

            size_t getSize() const;
            Priority getPriority() const;
            size_t getOffset() const;

            bool isHostCoherent();

            virtual Type getType() const = 0;
            virtual RawHandle getRawHandle() const = 0;
        protected:
            template<class T>
            Allocation(const CreateInfo<T>& info);

            inline void* mapMem();
            inline void unmapMem();

            template<typename T>
            VmaAllocationCreateInfo getAllocationCreateInfo(const CreateInfo<T>& info);

            // this is not going to be batched, as for batching I'd need to copy
            // the data onto a buffer I own anyways
            void copyDirectlyToAllocation(const std::span<uint8_t> data);

            VmaAllocation vmaAllocation;
            VmaAllocator vmaAllocator;
            VmaAllocationInfo vmaAllocationInfo;

        private:
            template<class T>
            void queueBufferForLoading(const CreateInfo<T>& info);
    };

    constexpr bool enable_enum_flag(Allocation::Flags);

    #include "allocation.tpp"
}

namespace std {
    template <> struct hash<mash::vk::Allocation::RawHandle> {
        size_t operator()(const mash::vk::Allocation::RawHandle& handle) {
            // the goyim are insane
            // no but seriously this is to avoid the strict type aliasing rules
            return *std::launder<const size_t>(reinterpret_cast<const size_t*>(&handle));
        }
    };
}
