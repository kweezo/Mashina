
project(testRunner
	VERSION 0.1.0
	LANGUAGES CXX)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests)

set(TESTS 
    testRunner.cpp
    devBuffCopySingle.cpp
    devBuffCopyMulti.cpp)

find_package(Vulkan)

foreach(file_path ${TESTS})
    string( REPLACE ".cpp" "" new_name ${file_path} )
    get_filename_component(filename ${new_name} NAME)   
    project(${filename}
    	VERSION 0.1.0
    	LANGUAGES CXX
    )   
    add_executable(${filename})
    target_include_directories(${filename} PUBLIC ${CMAKE_SOURCE_DIR}/include)
    target_sources(${filename} PUBLIC ${file_path})
    target_compile_options(${filename} PUBLIC ${DEFAULT_COMPILE_OPTIONS}) 
    target_link_libraries(${filename} glfw VulkanMemoryAllocator Vulkan::Vulkan mashina)
endforeach()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})