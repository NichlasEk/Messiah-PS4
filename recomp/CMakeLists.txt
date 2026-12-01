cmake_minimum_required(VERSION 3.16)
project(messiah_recomp C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)
find_package(OpenGL REQUIRED)

file(GLOB RECOMP_CHUNKS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/generated/chunk_*.c")

add_executable(messiah_recomp
    runtime/main.c
    runtime/recomp_runtime.c
    runtime/recomp_win32.c
    runtime/recomp_com.c
    hal/hal_sdl_gl.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../native/third_party/stb_vorbis.c"
    generated/dispatch.c
    ${RECOMP_CHUNKS}
)

set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/../native/third_party/stb_vorbis.c"
    PROPERTIES COMPILE_FLAGS "-w")

target_include_directories(messiah_recomp PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/runtime"
    "${CMAKE_CURRENT_SOURCE_DIR}/hal"
    "${CMAKE_CURRENT_SOURCE_DIR}/generated"
    ${SDL2_INCLUDE_DIRS}
)

target_compile_options(messiah_recomp PRIVATE
    -O1
    -Wno-unused-label
    -Wno-unused-variable
    -Wno-unused-parameter
)

target_link_libraries(messiah_recomp PRIVATE SDL2::SDL2 OpenGL::GL m)
