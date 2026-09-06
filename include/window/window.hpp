#pragma once

#include <atomic>
#include <stdexcept>
#include <string_view>
#include <vector>

#include <GLFW/glfw3.h>

namespace mash {
    class Window {
        public:
            struct CreateInfo {
                uint32_t width, height;
                std::string_view title;
            };

            Window();
            Window(CreateInfo& info);

            Window(Window&) = delete;

            Window(Window&&) noexcept;
            void operator=(Window&&) noexcept;

            ~Window();

            std::vector<std::string_view> getRequiredInstanceExtensions();

        private:
            // A wrapper to handle the lifetime of GLFW, created purely to help stick to RAII in case
            // the constructor throws, so we don't have to manually deinitialise it

            // The class is a singleton and there can only be one instance, so it existing is proof of the
            // GLFW context "ownership"
            class GLFWContext {
                public:
                    // The initialization happening in the default constructor is suboptimal, as it will
                    // happen even if the window's default constructor is invoked (i.e. nothing *should happen*)
                    // but unless it arises as an actual issue I'll leave it as be as the performance impact and
                    // implications are so far nonexistent
                    GLFWContext() = default;
                    GLFWContext(bool initialize);

                    GLFWContext(GLFWContext&) = delete;

                    GLFWContext(GLFWContext&&);
                    void operator=(GLFWContext&&);

                    ~GLFWContext();

                    bool isContextOwner() const;

                    static std::atomic_bool existentGLFWContext;
                private:
                    void initializeGLFWContext();

                    bool ownsLock;
            };

            void createWindow();

            GLFWContext glfwContext;
            GLFWwindow* window;
            CreateInfo info;

    };
}