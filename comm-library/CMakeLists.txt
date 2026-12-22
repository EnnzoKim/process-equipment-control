# 통신 라이브러리를 만드는 방법을 적은 파일. CMake라는 도구가 이 파일을 읽고 빌드한다.
cmake_minimum_required(VERSION 3.20)
project(comm_library CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 소스 파일의 한글 주석을 컴파일러가 올바로 읽게 한다.
if(MSVC)
    add_compile_options(/utf-8)
endif()

# 장비와 통신해 보는 콘솔 프로그램. 실행 파일 이름은 comm_console.exe가 된다.
# 새 .cpp 파일을 만들면 여기에 적어야 함께 컴파일된다.
add_executable(comm_console
    src/main.cpp
    src/equipment_link.cpp
    src/message.cpp
    src/serial_port.cpp
)

# C# 화면 프로그램이 불러 쓰는 DLL. 같은 통신 코드에 main 대신 창구(comm_api)를 붙인다.
add_library(comm_library SHARED
    src/comm_api.cpp
    src/equipment_link.cpp
    src/message.cpp
    src/serial_port.cpp
)
# DLL을 항상 build/dll 폴더에 만든다. 화면 프로그램이 이 자리에서 가져간다.
set_target_properties(comm_library PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "$<1:${CMAKE_SOURCE_DIR}/build/dll>"
)
