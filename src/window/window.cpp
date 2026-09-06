#include "window/window.hpp"

namespace mash {
    std::atomic_bool Window::GLFWContext::existentGLFWContext = false;

    Window::Window(): glfwContext(), window(nullptr), info() {

    }

    Window::Window(CreateInfo& info): glfwContext(true), window(nullptr), info(info) {
        createWindow();
    }

    Window::Window(Window&& other) noexcept {
        this->window = other.window;
        this->info = other.info;
        this->glfwContext = std::move(other.glfwContext);

        other.window = nullptr;
        other.info = {};
    }

    void Window::operator=(Window&& other) noexcept {
        new(this) Window(std::forward<Window&&>(other));
    }

    Window::~Window() {
        if (window) {
            glfwDestroyWindow(window);
        }
    }

    void Window::createWindow() {
        if (info.height < 0 || info.width < 0 ||
            info.title.empty()) {
                throw std::invalid_argument("Invalid GLFW window width, height or title");
        }

        window = glfwCreateWindow(info.width, info.height, info.title.data(), nullptr, nullptr);

        if (window == nullptr) {
            throw new std::runtime_error("Failed to create GLFW window");
        }
    }

    std::vector<std::string_view> Window::getRequiredInstanceExtensions() {
        if (!glfwContext.isContextOwner()) [[unlikely]] {
            throw std::runtime_error("Tried to get required extensions from uninitialised window");
        }

        uint32_t extensionCount = 0;
        const char** extensions = glfwGetRequiredInstanceExtensions(&extensionCount);

        std::vector<std::string_view> extensionVec;
        extensionVec.reserve(extensionCount);

        for (uint32_t i = 0; i < extensionCount; i++) {
            extensionVec.emplace_back(extensions[i]);
        }

        return extensionVec;
    }


    Window::GLFWContext::GLFWContext(bool initialized) {
        if(initialized) {
            initializeGLFWContext();
        }
    }

    Window::GLFWContext::GLFWContext(GLFWContext&& other) {
        this->ownsLock = other.ownsLock;

        other.ownsLock = false;
    }

    void Window::GLFWContext::operator=(GLFWContext&& other) {
        new(this) GLFWContext(std::forward<GLFWContext&&>(other));
    }

    Window::GLFWContext::~GLFWContext() {
        if(!ownsLock) {
            return;
        }

        glfwTerminate();

        existentGLFWContext = false;
    }

    void Window::GLFWContext::initializeGLFWContext() {
        if (existentGLFWContext) [[unlikely]] {
            throw std::runtime_error("GLFW context already initialised, cannot create window");
        }

        if (glfwInit() == GLFW_FALSE) [[unlikely]] {
            throw std::runtime_error("Failed to initialise GLFW");
        }

        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

        existentGLFWContext = true;
        ownsLock = true;
    }

    bool Window::GLFWContext::isContextOwner() const {
        return ownsLock;
    }
}