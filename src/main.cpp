#include "glad/glad.h"
#include "../crt/crt.h"
#include <GLFW/glfw3.h>
#include "flog/flog.h"
#include <fstream>
#include <volk/volk.h>
#include <portaudio.h>
#include "hardware.h"
#include "scan_controller.h"

const char* OPENGL_VERSIONS_GLSL[3] = {
    "#version 120",
    "#version 300 es",
    "#version 120"
};

const int OPENGL_VERSIONS_MAJOR[3] = {
    3,
    3,
    2
};

const int OPENGL_VERSIONS_MINOR[3] = {
    2,
    1,
    1
};

const bool OPENGL_VERSIONS_IS_ES[3] = {
    false,
    true,
    false
};

const int OPENGL_VERSION_COUNT = sizeof(OPENGL_VERSIONS_GLSL) / sizeof(char*);

void glfw_error_callback(int error, const char* description) {
    flog::error("Glfw Error {}: {}", error, description);
}

int main() {
    try {
        glfwSetErrorCallback(glfw_error_callback);
        if (!glfwInit()) { return -1; }

        // Enable 8x antialiasing
        glfwWindowHint(GLFW_SAMPLES, 8);
        GLFWmonitor* monitor = NULL;
        GLFWwindow* window = NULL;
        int width = 1280;
        int height = 720;
        int posx = 0;
        int posy = 0;
        
        #ifdef __APPLE__
            // GL 3.2 + GLSL 150
            const char* glsl_version = "#version 150";
            glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
            glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
            glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // 3.2+ only
            glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);           // Required on Mac

            // Create window with graphics context
            GLFWmonitor* monitor = glfwGetPrimaryMonitor();
            window = glfwCreateWindow(width, height, "SDR++ v" VERSION_STR " (Built at " __TIME__ ", " __DATE__ ")", NULL, NULL);
            if (window == NULL) {
                return -1;
            }
            glfwMakeContextCurrent(window);
        #else
            const char* glsl_version = "#version 120";
            
            for (int i = 0; i < OPENGL_VERSION_COUNT; i++) {
                glsl_version = OPENGL_VERSIONS_GLSL[i];
                glfwWindowHint(GLFW_CLIENT_API, OPENGL_VERSIONS_IS_ES[i] ? GLFW_OPENGL_ES_API : GLFW_OPENGL_API);
                glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, OPENGL_VERSIONS_MAJOR[i]);
                glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, OPENGL_VERSIONS_MINOR[i]);
                glfwWindowHint(GLFW_DOUBLEBUFFER, GL_FALSE);

                // Create window with graphics context
                monitor = glfwGetPrimaryMonitor();
                window = glfwCreateWindow(width, height, "OpenGL CRT Emulator", NULL, NULL);
                if (window == NULL) {
                    flog::info("OpenGL {}.{} {}was not supported", OPENGL_VERSIONS_MAJOR[i], OPENGL_VERSIONS_MINOR[i], OPENGL_VERSIONS_IS_ES[i] ? "ES " : "");
                    continue;
                }
                flog::info("Using OpenGL {}.{}{}", OPENGL_VERSIONS_MAJOR[i], OPENGL_VERSIONS_MINOR[i], OPENGL_VERSIONS_IS_ES[i] ? " ES" : "");
                glfwMakeContextCurrent(window);
                break;
            }
        #endif

        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
            flog::error("Failed to initialize GLAD");
            return -1;
        }

        // Open the hardware
        hw::Device dev = hw::open();

        // Initialize the CRT
        crt::Display crt(1280, 720);

        // Initialize the scan controller
        ScanController con(&dev.out, &crt.in);

        // Start the device
        dev.start();

        // Start the scan controller
        con.start();

        auto lastTime = std::chrono::high_resolution_clock::now();

        bool fullscreen = false;
        bool first = true;
        int lastDisplayW = 0, lastDisplayH = 0;
        while (!glfwWindowShouldClose(window)) {
            glfwPollEvents();

            // Toggle fullscreen
            if (glfwGetKey(window, GLFW_KEY_F11) == GLFW_PRESS) {
                fullscreen = !fullscreen;
                if (fullscreen) {
                    glfwGetWindowSize(window, &width, &height);
                    glfwGetWindowPos(window, &posx, &posy);
                    const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
                    glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, 0);
                }
                else {
                    glfwSetWindowMonitor(window, nullptr, posx, posy, width, height, 0);
                }
            }

            glfwGetWindowSize(window, &width, &height);

            if (width > 0 && height > 0) {
                // Get window size
                int display_w, display_h;
                glfwGetFramebufferSize(window, &display_w, &display_h);

                // If the fb was resized, update
                if (lastDisplayW != display_w || lastDisplayH != display_h) {
                    flog::debug("Size changed: {},{}", display_w, display_h);
                    crt.setSize(display_w, display_h);
                    lastDisplayW = display_w;
                    lastDisplayH = display_h;
                }

                // Render a frame
                crt.render();
                glFinish();

                auto now = std::chrono::high_resolution_clock::now();
                //flog::debug("Frame time: {}ms", (double)((now - lastTime).count()) * 1e-6);
                lastTime = now;

                glfwSwapInterval(true);
                glfwSwapBuffers(window);
            }
        }

        flog::info("Exiting");

        // Close the device
        dev.close();

        glfwDestroyWindow(window);
        glfwTerminate();

        return 0;
    }
    catch (const std::exception& e) {
        flog::error("{}", e.what());
        return -1;
    }
}