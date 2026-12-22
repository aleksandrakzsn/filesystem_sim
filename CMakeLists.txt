cmake_minimum_required(VERSION 3.16)
project(FileSystemSimulator)

set(CMAKE_CXX_STANDARD 17)

add_executable(main file_system.cpp main.cpp)

add_executable(tests
    main_test.cpp
    test_file.cpp
    test_directory.cpp
    test_filesystem.cpp
    file_system.cpp
)

target_link_libraries(tests gtest gtest_main pthread)
