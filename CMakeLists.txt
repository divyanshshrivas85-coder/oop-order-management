cmake_minimum_required(VERSION 3.16)
project(AITR_OrderManagement LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# ----------------------------------------------------------------------------
# Dependencies: prefer vendored third_party/ (offline, zero HTML/CSS/JS/Py),
# or automatically fetch Dear ImGui + GLFW + stb_image.h via FetchContent.
# ----------------------------------------------------------------------------
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")
set(STB_DIR   "${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb")
set(GLFW_DIR  "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glfw")

if(NOT EXISTS "${IMGUI_DIR}/imgui.cpp")
    message(STATUS "Fetching Dear ImGui v1.91.6...")
    FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.91.6
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(imgui)
    set(IMGUI_DIR "${imgui_SOURCE_DIR}")
endif()

if(NOT EXISTS "${STB_DIR}/stb_image.h")
    message(STATUS "Fetching stb_image.h...")
    FetchContent_Declare(
        stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG master
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(stb)
    set(STB_DIR "${stb_SOURCE_DIR}")
endif()

find_package(OpenGL REQUIRED)

set(IMGUI_SOURCES
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp"
)

set(APP_SOURCES
    src/main.cpp
    src/User.cpp
    src/Order.cpp
    src/UIManager.cpp
    ${IMGUI_SOURCES}
)

add_executable(${PROJECT_NAME} ${APP_SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    include
    "${IMGUI_DIR}"
    "${IMGUI_DIR}/backends"
    "${STB_DIR}"
)

if(WIN32 AND EXISTS "${GLFW_DIR}/lib/libglfw3.a")
    target_include_directories(${PROJECT_NAME} PRIVATE "${GLFW_DIR}/include")
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "${GLFW_DIR}/lib/libglfw3.a"
        OpenGL::GL
        gdi32
        user32
        shell32
        imm32
    )
else()
    find_package(glfw3 QUIET)
    if(NOT glfw3_FOUND)
        message(STATUS "Fetching GLFW 3.3.10...")
        FetchContent_Declare(
            glfw
            GIT_REPOSITORY https://github.com/glfw/glfw.git
            GIT_TAG 3.3.10
            GIT_SHALLOW TRUE
        )
        set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
        set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
        set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(glfw)
    endif()
    target_link_libraries(${PROJECT_NAME} PRIVATE glfw OpenGL::GL)
    if(WIN32)
        target_link_libraries(${PROJECT_NAME} PRIVATE gdi32 user32 shell32 imm32)
    endif()
endif()

# Copy assets next to the compiled executable
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
)
