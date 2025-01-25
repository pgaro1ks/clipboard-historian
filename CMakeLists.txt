cmake_minimum_required(VERSION 3.10)
project(clipboard-historian VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic")

# Source files
set(SOURCES
    src/main.cpp
    src/clipboard_monitor.cpp
    src/history_database.cpp
)

# Create executable
add_executable(clipboard-historian ${SOURCES})

# Include directories
target_include_directories(clipboard-historian PRIVATE ${CMAKE_SOURCE_DIR}/include)

# Install target
install(TARGETS clipboard-historian DESTINATION bin)
