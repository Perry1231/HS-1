cmake_minimum_required(VERSION 3.14...3.30)

# 1. Suppress FetchContent policies
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

project(HS1_App CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# 2. Fetch JSON
FetchContent_Declare(
    json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json)

# 3. Fetch Raylib (force as a static library)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(raylib)

# 4. Main project
add_executable(HS1_App
    app/main.cpp
    app/skeleton_kinematics.cpp
    app/file_utils.cpp
    app/viewport_3d.cpp
    app/ui_screens.cpp
    core/serial_reader.cpp
    core/udp_streamer.cpp
)

target_include_directories(HS1_App PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/app
    ${CMAKE_CURRENT_SOURCE_DIR}/core
)

target_link_libraries(HS1_App PRIVATE
    raylib
    nlohmann_json::nlohmann_json
)

if(WIN32)
    target_link_libraries(HS1_App PRIVATE winmm setupapi gdi32 opengl32 ws2_32)

    # Embed MinGW runtime (libstdc++, libgcc, winpthread) inside the .exe
    if(MINGW)
        target_link_options(HS1_App PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()



# 5. Automatically copy the Models folder next to HS1_App.exe after building
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Models")
    add_custom_command(TARGET HS1_App POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/Models"
            "$<TARGET_FILE_DIR:HS1_App>/Models"
        COMMENT "Copying Models/ directory next to HS1_App.exe..."
    )
endif()