cmake_minimum_required(VERSION 3.28.3)

include(FetchContent)

project(mashina
	VERSION 0.1.0
	LANGUAGES CXX
)
list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)

#set(CMAKE_CXX_STANDARD 29)
#set(CMAKE_CXX_COMPILER "/opt/gcc-latest/bin/g++") cmake tweaks if i use this
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

set(DEFAULT_COMPILE_OPTIONS -freflection -Wsfinae-incomplete=2 -Werror -Wall -std=c++29 -fconcepts-diagnostics-depth=2)

option(debug "Build with debug flags" OFF)

add_compile_options(-Wall) #-mno-avx512f if that will ever fucking work
if(debug)
	add_compile_options(-ggdb3 -O0)
else()
    add_compile_options(-O3)
endif()

FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG        92dcf4ce74f2e2554a98fea09be7c705c17daa5a # 3.5.1
  FIND_PACKAGE_ARGS NAMES glfw)

FetchContent_MakeAvailable(glfw)

FetchContent_Declare(
  VulkanMemoryAllocator
  GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
  GIT_TAG        3aa921224c154a0d2c43912bc88e1c42ce1f7607 # 3.4.0
  FIND_PACKAGE_ARGS NAMES VulkanMemoryAllocator)

FetchContent_MakeAvailable(VulkanMemoryAllocator)

FetchContent_Declare(
  Vulkan-Headers
  GIT_REPOSITORY https://github.com/KhronosGroup/Vulkan-Headers.git
  GIT_TAG        ee2ec5fd83dafce291024683b50dc89219333076 # 1.4.362
  FIND_PACKAGE_ARGS NAMES Vulkan-Headers)

FetchContent_MakeAvailable(Vulkan-Headers)


add_library(mashina)
add_subdirectory(${CMAKE_SOURCE_DIR}/src) # makes sure all the source files are added

target_include_directories(mashina SYSTEM PRIVATE
  "${FETCHCONTENT_BASE_DIR}/glfw-src/include"
  "${FETCHCONTENT_BASE_DIR}/vulkanmemoryallocator-src/include"
  "${FETCHCONTENT_BASE_DIR}/vulkan-headers-src/include"
)

find_package(Vulkan)

target_include_directories(mashina PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(mashina glfw VulkanMemoryAllocator Vulkan::Vulkan)
target_compile_options(mashina PUBLIC ${DEFAULT_COMPILE_OPTIONS} -fsanitize=address)
target_link_options(mashina PUBLIC -fsanitize=address)
# also sketchymaxxign
# yes really, cpp29 its for https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p2287r6.html
# because MY GOD how is this only now a thing

add_subdirectory(${CMAKE_SOURCE_DIR}/src/tests)
