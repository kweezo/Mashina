#include "core/debug/debug_messenger.hpp"

#include "common/error.hpp"
#include "common/log.hpp"

namespace mash::vk {
    DebugMessenger::DebugMessenger(CreateInfo& info): vkDebugMessenger(VK_NULL_HANDLE), instance(&info.instance){
        createMessenger();
    }

    DebugMessenger::DebugMessenger(DebugMessenger&& other): vkDebugMessenger(other.vkDebugMessenger) {
        this->instance = other.instance;
        this->vkDebugMessenger  = other.vkDebugMessenger;

        other.instance = nullptr;
        other.vkDebugMessenger = VK_NULL_HANDLE;
    }

    void DebugMessenger::operator=(DebugMessenger&& other) {
        new(this) DebugMessenger(std::forward<DebugMessenger>(other));
    }

    DebugMessenger::~DebugMessenger() {
        if (vkDebugMessenger == VK_NULL_HANDLE) {
            return;
        }

        PFN_vkDestroyDebugUtilsMessengerEXT vkDestroyDebugUtilsMessenger = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>
         (vkGetInstanceProcAddr(*instance, "vkDestroyDebugUtilsMessengerEXT"));

        vkDestroyDebugUtilsMessenger(*instance, vkDebugMessenger, nullptr);
    }

    std::string_view DebugMessenger::getRequiredExtName() {
        return VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    }

    VkDebugUtilsMessengerCreateInfoEXT DebugMessenger::getVkCreateInfo() {
        VkDebugUtilsMessengerCreateInfoEXT messengerInfo{};
        messengerInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        messengerInfo.messageSeverity =
        (VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT |
         VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT);

        messengerInfo.messageType =
        (VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
         VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT);

        messengerInfo.pfnUserCallback = DebugMessenger::debugCallback;

        return messengerInfo;
    }

    void DebugMessenger::createMessenger() {
        PFN_vkCreateDebugUtilsMessengerEXT vkCreateDebugUtilsMessenger = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>
         (vkGetInstanceProcAddr(*instance, "vkCreateDebugUtilsMessengerEXT"));

        VkDebugUtilsMessengerCreateInfoEXT messengerInfo = getVkCreateInfo();

        MASH_VK_ASSERT(
            vkCreateDebugUtilsMessenger(*instance, &messengerInfo, nullptr, &vkDebugMessenger)
        );
    }

    VKAPI_ATTR VkBool32 VKAPI_CALL DebugMessenger::debugCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT severity , VkDebugUtilsMessageTypeFlagsEXT type,
        const VkDebugUtilsMessengerCallbackDataEXT* mssg, void* pData) {

            if(severity < VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
                return VK_FALSE;
            }

            switch (severity) {
                case VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT:
                    log_info("{}", mssg->pMessage);
                    break;
                case VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT:
                    log_warn("{}", mssg->pMessage);
                    break;
                case VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT:
                    log_err("{}", mssg->pMessage);
                    break;
                default:
                    log_err("Invalid severity value in debug callback");
            }

        return VK_FALSE;
    }
}