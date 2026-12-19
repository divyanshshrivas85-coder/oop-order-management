#include "UIManager.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <cstdio>
#include <exception>
#include <iostream>

#if defined(_WIN32)
#include <windows.h>
#endif

static void glfwErrorCallback(int error, const char* description) {
    std::cerr << "[GLFW Error " << error << "] " << description << std::endl;
}

int main(int /*argc*/, char** /*argv*/) {
    glfwSetErrorCallback(glfwErrorCallback);
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW!" << std::endl;
        return 1;
    }

    // OpenGL 3.0 Core/Compat context for broad Windows/Intel/AMD/NVIDIA support
    const char* glslVersion = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_SAMPLES, 4);

    // Query primary monitor work area so the window always fits crisply on any display/DPI
    int winW = 1360;
    int winH = 820;
    int winX = 60;
    int winY = 40;
    GLFWmonitor* primary = glfwGetPrimaryMonitor();
    if (primary) {
        int waX = 0, waY = 0, waW = 0, waH = 0;
        glfwGetMonitorWorkarea(primary, &waX, &waY, &waW, &waH);
        if (waW > 600 && waH > 400) {
            winW = (waW - 48 < 1420) ? (waW - 48) : 1420;
            winH = (waH - 64 < 860) ? (waH - 64) : 860;
            winX = waX + (waW - winW) / 2;
            winY = waY + (waH - winH) / 2;
        }
    }

    GLFWwindow* window = glfwCreateWindow(
        winW,
        winH,
        "AITR Indore - Smart Order Management System (100% C++ OOPM Mini Project)",
        nullptr,
        nullptr
    );
    if (!window) {
        std::cerr << "Failed to create GLFW OpenGL window!" << std::endl;
        glfwTerminate();
        return 1;
    }

    glfwSetWindowPos(window, winX, winY);
    glfwSetWindowSizeLimits(window, 1100, 660, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable VSync for smooth 60 FPS rendering

    // Initialize Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr; // Keep workspace clean (no stray imgui.ini)

    // Initialize Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glslVersion);

    int exitCode = 0;
    // OOP Concept: Exception Handling
    try {
        // OOP Concept: Classes and Objects
        aitr::UIManager ui(window);
        if (!ui.initialize()) {
            std::cerr << "UIManager initialization failed!" << std::endl;
            exitCode = 1;
        } else {
            double lastTime = glfwGetTime();
            while (!glfwWindowShouldClose(window)) {
                glfwPollEvents();

                double now = glfwGetTime();
                double dt = now - lastTime;
                lastTime = now;
                if (dt > 0.1) dt = 0.1;

                // Start Dear ImGui frame
                ImGui_ImplOpenGL3_NewFrame();
                ImGui_ImplGlfw_NewFrame();
                ImGui::NewFrame();

                ui.renderFrame(dt);

                // Rendering
                ImGui::Render();
                int displayW = 0;
                int displayH = 0;
                glfwGetFramebufferSize(window, &displayW, &displayH);
                glViewport(0, 0, displayW, displayH);
                glClearColor(0.039f, 0.067f, 0.157f, 1.0f); // Deep Navy #0A1128
                glClear(GL_COLOR_BUFFER_BIT);
                ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

                glfwSwapBuffers(window);
            }
            ui.shutdown();
        }
    } catch (const std::exception& e) {
        std::cerr << "[FATAL EXCEPTION] " << e.what() << std::endl;
        exitCode = 1;
    }

    // Cleanup Dear ImGui & GLFW
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return exitCode;
}
