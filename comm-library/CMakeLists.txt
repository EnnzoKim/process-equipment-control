cmake_minimum_required(VERSION 3.20)
project(comm_library CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)
endif()

add_executable(comm_console
    src/main.cpp
    src/equipment_link.cpp
    src/message.cpp
    src/serial_port.cpp
)

add_library(comm_library SHARED
    src/comm_api.cpp
    src/equipment_link.cpp
    src/message.cpp
    src/serial_port.cpp
)
set_target_properties(comm_library PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_SOURCE_DIR}/build/dll>"
)
