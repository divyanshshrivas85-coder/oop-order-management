@echo off
setlocal EnableDelayedExpansion

echo ============================================================================
echo  AITR Indore - CSIT OOPM Mini Project (100%% Pure C++ GUI Build Script)
echo  Dear ImGui + GLFW + OpenGL3 + stb_image.h
echo ============================================================================

:: Locate g++ (prefer PATH, fallback to C:\MinGW\bin\g++.exe)
where g++ >nul 2>nul
if %ERRORLEVEL% EQU 0 (
    set "CXX=g++"
) else if exist "C:\MinGW\bin\g++.exe" (
    set "CXX=C:\MinGW\bin\g++.exe"
    set "PATH=C:\MinGW\bin;!PATH!"
) else (
    echo [ERROR] g++ compiler not found! Install MinGW or MSYS2 and try again.
    exit /b 1
)

echo [INFO] Using compiler: %CXX%

set "BUILD_DIR=build"
if not exist "%BUILD_DIR%" mkdir "%BUILD_DIR%"
if not exist "data" mkdir "data"

:: Use dynamic GLFW import library + glfw3.dll if present (most compatible across MinGW versions)
if exist "third_party\glfw\lib\libglfw3dll.a" (
    set "GLFW_LINK=third_party\glfw\lib\libglfw3dll.a"
    copy /Y "third_party\glfw\lib\glfw3.dll" "%BUILD_DIR%\glfw3.dll" >nul
) else (
    set "GLFW_LINK=third_party\glfw\lib\libglfw3.a"
)

echo [1/2] Compiling C++ sources and Dear ImGui backend...
"%CXX%" -std=c++14 -O2 -Wall -Wextra -Wno-strict-overflow ^
    -Iinclude ^
    -Ithird_party/imgui ^
    -Ithird_party/imgui/backends ^
    -Ithird_party/glfw/include ^
    -Ithird_party/stb ^
    src/main.cpp ^
    src/User.cpp ^
    src/Order.cpp ^
    src/UIManager.cpp ^
    third_party/imgui/imgui.cpp ^
    third_party/imgui/imgui_draw.cpp ^
    third_party/imgui/imgui_tables.cpp ^
    third_party/imgui/imgui_widgets.cpp ^
    third_party/imgui/backends/imgui_impl_glfw.cpp ^
    third_party/imgui/backends/imgui_impl_opengl3.cpp ^
    "%GLFW_LINK%" ^
    -lopengl32 -lgdi32 -luser32 -lshell32 -limm32 -lole32 -luuid ^
    -static-libgcc -static-libstdc++ ^
    -mwindows ^
    -o "%BUILD_DIR%\aitr_order_gui.exe"

if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Build failed!
    exit /b 1
)

echo [2/2] Copying assets...
if not exist "%BUILD_DIR%\assets" mkdir "%BUILD_DIR%\assets"
copy /Y "assets\acropolis-logo.png" "%BUILD_DIR%\assets\acropolis-logo.png" >nul

echo [SUCCESS] Built %BUILD_DIR%\aitr_order_gui.exe
echo [TIP] Run: %BUILD_DIR%\aitr_order_gui.exe
endlocal
