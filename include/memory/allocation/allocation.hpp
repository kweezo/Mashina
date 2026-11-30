#pragma once

#include <new>
#include <span>
#include <optional>
#include <print>

#include "memory/allocator/allocator.hpp"
#include "common/enum_flags.hpp"
#include "common/error.hpp"

namespace mash::vk {
    class Allocation {
        friend class AllocationLoader;

        public:
            //This is a bit messy and bit mixed up,
            // it could be 2 enums but to an outside user its all the same
            // but 
            enum class Flags : uint32_t {
                HOST_LOCAL = 0b1,
                DEVICE_LOCAL = 0b10,
                SEQ_WRITE = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT,
                RANDOM_ACCESS = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
            };

            template<class T>
            struct CreateInfo {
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
            size_t getOffset() const;

            bool isHostVisible();

            inline void* mapMem();
            inline void unmapMem();

            virtual Type getType() const = 0;
            virtual RawHandle getRawHandle() const = 0;
        protected:
            template<class T>
            Allocation(const CreateInfo<T>& info, const Allocator& allocator);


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

    constexpr size_t rawHandleToNumber(const mash::vk::Allocation::RawHandle& handle) {
        return *std::launder<const size_t>(reinterpret_cast<const size_t*>(&handle));
    }

    //FIGURE OUT WHY NOT GLOBAL FUCK EM
    constexpr bool operator==(const mash::vk::Allocation::RawHandle& a, const mash::vk::Allocation::RawHandle& b) {
        return rawHandleToNumber(a) == rawHandleToNumber(b);
    }
}

namespace std {
    template <> struct hash<mash::vk::Allocation::RawHandle> {
        size_t operator()(const mash::vk::Allocation::RawHandle& handle) const {
            // the goyim are insane
            // no but seriously this is to avoid the strict type aliasing rules
            return rawHandleToNumber(handle);
        }
    };
}
