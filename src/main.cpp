#include <glad/gl.h>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#include "urbanflow/CityScene.hpp"
#include "urbanflow/Hud.hpp"
#include "urbanflow/Shader.hpp"

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>

namespace {

constexpr int WINDOW_WIDTH = 1440;
constexpr int WINDOW_HEIGHT = 900;

struct AppState {
    float yaw = 45.0F;
    float pitch = 38.0F;
    float distance = 50.0F;
    glm::vec3 target{0.0F, 1.0F, 0.0F};
    double lastCursorX = 0.0;
    double lastCursorY = 0.0;
    bool dragging = false;
    bool orthographic = false;
    bool showBoundary = false;
    bool paused = false;
    bool demoActive = false;
    bool resetRequested = false;
    float demoTime = 0.0F;
    float savedYaw = 45.0F;
    float savedPitch = 38.0F;
    float savedDistance = 50.0F;
    glm::vec3 savedTarget{0.0F, 1.0F, 0.0F};
    bool savedOrthographic = false;
};

void toggleGuidedDemo(AppState& state) {
    if (!state.demoActive) {
        state.savedYaw = state.yaw;
        state.savedPitch = state.pitch;
        state.savedDistance = state.distance;
        state.savedTarget = state.target;
        state.savedOrthographic = state.orthographic;
        state.demoActive = true;
        state.demoTime = 0.0F;
        return;
    }

    state.demoActive = false;
    state.yaw = state.savedYaw;
    state.pitch = state.savedPitch;
    state.distance = state.savedDistance;
    state.target = state.savedTarget;
    state.orthographic = state.savedOrthographic;
}

void resetApplication(AppState& state) {
    state.yaw = 45.0F;
    state.pitch = 38.0F;
    state.distance = 50.0F;
    state.target = {0.0F, 1.0F, 0.0F};
    state.orthographic = false;
    state.paused = false;
    state.demoActive = false;
    state.demoTime = 0.0F;
    state.resetRequested = true;
}

void updateGuidedDemo(AppState& state, float deltaTime) {
    if (!state.demoActive) return;
    state.demoTime += deltaTime;
    if (state.demoTime >= 24.0F) state.demoTime -= 24.0F;

    const int segment = static_cast<int>(state.demoTime / 6.0F);
    const float segmentTime = std::fmod(state.demoTime, 6.0F);
    state.target = {0.0F, 1.0F, 0.0F};
    switch (segment) {
    case 0:
        state.orthographic = false;
        state.yaw = 35.0F + segmentTime * 5.0F;
        state.pitch = 38.0F;
        state.distance = 50.0F;
        break;
    case 1:
        state.orthographic = true;
        state.yaw = 25.0F;
        state.pitch = 78.0F;
        state.distance = 50.0F;
        break;
    case 2:
        state.orthographic = false;
        state.yaw = 25.0F + segmentTime * 7.0F;
        state.pitch = 25.0F;
        state.distance = 32.0F;
        break;
    default:
        state.orthographic = false;
        state.yaw = 145.0F + segmentTime * 4.0F;
        state.pitch = 48.0F;
        state.distance = 39.0F;
        break;
    }
}

std::string guidedDemoLabel(const AppState& state) {
    if (!state.demoActive) return "OFF";
    switch (static_cast<int>(state.demoTime / 6.0F)) {
    case 0: return "CITY OVERVIEW";
    case 1: return "ORTHOGRAPHIC MAP";
    case 2: return "STREET DETAIL";
    default: return "SIGNALS + QUEUES";
    }
}

void framebufferSizeCallback(GLFWwindow*, int width, int height) {
    glViewport(0, 0, width, height);
}

void errorCallback(int error, const char* description) {
    std::cerr << "GLFW error " << error << ": " << description << '\n';
}

void keyCallback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) {
        return;
    }

    auto* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    switch (key) {
    case GLFW_KEY_ESCAPE:
        glfwSetWindowShouldClose(window, GLFW_TRUE);
        break;
    case GLFW_KEY_O:
        state->orthographic = true;
        break;
    case GLFW_KEY_P:
        state->orthographic = false;
        break;
    case GLFW_KEY_V:
        state->showBoundary = !state->showBoundary;
        break;
    case GLFW_KEY_SPACE:
        state->paused = !state->paused;
        break;
    case GLFW_KEY_R:
        resetApplication(*state);
        break;
    case GLFW_KEY_G:
        toggleGuidedDemo(*state);
        break;
    default:
        break;
    }
}

void cursorPositionCallback(GLFWwindow* window, double x, double y) {
    auto* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!state->dragging) {
        state->lastCursorX = x;
        state->lastCursorY = y;
        return;
    }

    const float deltaX = static_cast<float>(x - state->lastCursorX);
    const float deltaY = static_cast<float>(y - state->lastCursorY);
    state->lastCursorX = x;
    state->lastCursorY = y;
    state->yaw += deltaX * 0.24F;
    state->pitch = std::clamp(state->pitch - deltaY * 0.20F, 12.0F, 78.0F);
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        auto* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
        state->dragging = action == GLFW_PRESS;
        glfwGetCursorPos(window, &state->lastCursorX, &state->lastCursorY);
    }
}

void scrollCallback(GLFWwindow* window, double, double yOffset) {
    auto* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    state->distance = std::clamp(state->distance - static_cast<float>(yOffset) * 2.8F, 16.0F, 105.0F);
}

void processCameraMovement(GLFWwindow* window, AppState& state, float deltaTime) {
    const float yaw = glm::radians(state.yaw);
    const glm::vec3 forward{-std::sin(yaw), 0.0F, -std::cos(yaw)};
    const glm::vec3 right{std::cos(yaw), 0.0F, -std::sin(yaw)};
    const float speed = 14.0F * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) state.target += forward * speed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) state.target -= forward * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) state.target += right * speed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) state.target -= right * speed;
}

glm::mat4 makeViewMatrix(const AppState& state) {
    const float yaw = glm::radians(state.yaw);
    const float pitch = glm::radians(state.pitch);
    const glm::vec3 offset{std::cos(pitch) * std::sin(yaw) * state.distance,
                           std::sin(pitch) * state.distance,
                           std::cos(pitch) * std::cos(yaw) * state.distance};
    return glm::lookAt(state.target + offset, state.target, glm::vec3(0.0F, 1.0F, 0.0F));
}

glm::mat4 makeProjectionMatrix(const AppState& state, int width, int height) {
    const float aspect = static_cast<float>(std::max(width, 1)) / static_cast<float>(std::max(height, 1));
    if (state.orthographic) {
        constexpr float halfHeight = 28.0F;
        return glm::ortho(-halfHeight * aspect, halfHeight * aspect, -halfHeight, halfHeight,
                          0.1F, 180.0F);
    }
    return glm::perspective(glm::radians(48.0F), aspect, 0.1F, 180.0F);
}

} // namespace

int main(int argc, char* argv[]) {
    glfwSetErrorCallback(errorCallback);
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return EXIT_FAILURE;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT,
                                          "UrbanFlow | Interactive City MVP", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwMakeContextCurrent(window);
    if (!gladLoadGL(glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }

    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);

    AppState state;
    glfwSetWindowUserPointer(window, &state);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetKeyCallback(window, keyCallback);
    glfwSetCursorPosCallback(window, cursorPositionCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetScrollCallback(window, scrollCallback);

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    framebufferSizeCallback(window, framebufferWidth, framebufferHeight);

    int exitCode = EXIT_SUCCESS;
    try {
        const auto executableDirectory =
            std::filesystem::absolute(argc > 0 ? argv[0] : "UrbanFlow.exe").parent_path();
        const auto shaderDirectory = executableDirectory / "shaders";

        urbanflow::Shader shader(shaderDirectory / "basic.vert", shaderDirectory / "basic.frag");
        urbanflow::Shader hudShader(shaderDirectory / "hud.vert", shaderDirectory / "hud.frag");
        urbanflow::CityScene city;
        urbanflow::Hud hud;

        std::cout << "UrbanFlow city MVP ready.\n"
                  << "W/A/S/D move | Left drag orbit | Scroll zoom | O orthographic | P perspective\n"
                  << "Space pause traffic | V show viewing boundary | G guided demo | R reset all | Esc quit\n"
                  << "OpenGL version: " << glGetString(GL_VERSION) << '\n'
                  << "Graphics renderer: " << glGetString(GL_RENDERER) << '\n';

        double previousFrameTime = glfwGetTime();
        while (!glfwWindowShouldClose(window)) {
            const double currentFrameTime = glfwGetTime();
            const float deltaTime = std::min(static_cast<float>(currentFrameTime - previousFrameTime),
                                             0.05F);
            previousFrameTime = currentFrameTime;
            if (state.resetRequested) {
                city.reset();
                state.resetRequested = false;
            }
            processCameraMovement(window, state, deltaTime);
            updateGuidedDemo(state, deltaTime);
            city.update(deltaTime, state.paused);

            glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
            glClearColor(0.42F, 0.63F, 0.76F, 1.0F);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            shader.use();
            shader.setMat4("view", makeViewMatrix(state));
            shader.setMat4("projection", makeProjectionMatrix(state, framebufferWidth, framebufferHeight));
            city.render(shader, state.showBoundary);

            hud.render(hudShader, framebufferWidth, framebufferHeight,
                       state.orthographic ? "ORTHOGRAPHIC" : "PERSPECTIVE",
                       city.horizontalGreen() ? "E/W GREEN" : "N/S GREEN", state.paused,
                       state.showBoundary, guidedDemoLabel(state));

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    } catch (const std::exception& exception) {
        std::cerr << "UrbanFlow error: " << exception.what() << '\n';
        exitCode = EXIT_FAILURE;
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    std::cout << "UrbanFlow closed.\n";
    return exitCode;
}
