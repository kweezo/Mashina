#pragma once

#include <stdexcept>
#include <source_location>

#include <vulkan/vulkan.h>

#define MASH_VK_ASSERT(x)\
if(VkResult res = x; res != VK_SUCCESS) [[unlikely]] {\
    throw std::runtime_error((std::string)"Call to " + #x + " failed at "\
         + __FILE__ + "@" + __PRETTY_FUNCTION__ + ":" + std::to_string(__LINE__) + " with code " + std::to_string(res));\
    }
