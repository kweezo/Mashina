target_sources(mashina
    PRIVATE
        main.cpp)

add_subdirectory(window)
add_subdirectory(core)
add_subdirectory(concurrency)
add_subdirectory(memory)