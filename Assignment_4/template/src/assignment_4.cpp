#include <cstdlib>
#include <iostream>

#include "ground.h"
#include "mygl/camera.h"
#include "mygl/mesh.h"
#include "mygl/shader.h"
#include "ornithopter.h"

// Information for the location of the spot lights of the ornithopter (Task 4, 5, 6):
// two front lights at:
// position = {0.46, 0.56, 2.95}
// position = {-0.46, 0.56, 2.95}
// and one red light at the tail:
// position = {0.0, 2.29, -7.75}

// Render modes, cycled with the R key.
enum eRenderMode {
    COLOR = 0, // render diffuse colors
    NORMAL,    // render normals
    MODE_COUNT
};

// Struct holding all necessary state variables for scene.
struct {
    bool cameraFollowOrnithopter;
    float zoomSpeedMultiplier;
    eRenderMode renderMode;

    // Camera
    Camera camera;

    // Game objects
    Ground ground;
    Ornithopter ornithopter;

    // Shader
    ShaderProgram shaderColor;
    ShaderProgram shaderNormal;

} sScene;

// Struct holding all state variables for input.
struct {
    bool mouseLeftButtonPressed = false;
    Vector2D mousePressStart;
    bool keyPressed[Ornithopter::eControl::CONTROL_COUNT] = {false, false, false, false,
                                                             false, false, false, false};
} sInput;

// GLFW callback function for keyboard events.
void callbackKey(GLFWwindow *window, int key, int scancode, int action, int mods) {
    // Close window on escape.
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }

    // Make screenshot and save in work directory.
    if (key == GLFW_KEY_P && action == GLFW_PRESS) {
        screenshotToPNG("screenshot.png");
    }

    // Input for camera control.
    if (key == GLFW_KEY_1 && action == GLFW_PRESS) {
        sScene.cameraFollowOrnithopter = false;
        sScene.camera.lookAt = {0.0f, 0.0f, 0.0f};
        cameraUpdateOrbit(sScene.camera, {0.0f, 0.0f}, 0.0f);
    }
    if (key == GLFW_KEY_2 && action == GLFW_PRESS) {
        sScene.cameraFollowOrnithopter = true;
    }

    // Toggle render mode: color -> normal -> Blinn-Phong
    if (key == GLFW_KEY_R && action == GLFW_PRESS) {
        sScene.renderMode = static_cast<eRenderMode>((static_cast<int>(sScene.renderMode) + 1) %
                                                     eRenderMode::MODE_COUNT);
    }

    // Input for ornithopter control.
    if (key == GLFW_KEY_W) {
        sInput.keyPressed[Ornithopter::eControl::PITCH_DOWN] =
            (action == GLFW_PRESS || action == GLFW_REPEAT);
    }
    if (key == GLFW_KEY_S) {
        sInput.keyPressed[Ornithopter::eControl::PITCH_UP] =
            (action == GLFW_PRESS || action == GLFW_REPEAT);
    }

    if (key == GLFW_KEY_A) {
        sInput.keyPressed[Ornithopter::eControl::ROLL_LEFT] =
            (action == GLFW_PRESS || action == GLFW_REPEAT);
    }
    if (key == GLFW_KEY_D) {
        sInput.keyPressed[Ornithopter::eControl::ROLL_RIGHT] =
            (action == GLFW_PRESS || action == GLFW_REPEAT);
    }

    if (key == GLFW_KEY_Q) {
        sInput.keyPressed[Ornithopter::eControl::YAW_LEFT] =
            (action == GLFW_PRESS || action == GLFW_REPEAT);
    }
    if (key == GLFW_KEY_E) {
        sInput.keyPressed[Ornithopter::eControl::YAW_RIGHT] =
            (action == GLFW_PRESS || action == GLFW_REPEAT);
    }

    if (key == GLFW_KEY_LEFT_SHIFT) {
        sInput.keyPressed[Ornithopter::eControl::THROTTLE_UP] =
            (action == GLFW_PRESS || action == GLFW_REPEAT);
    }
    if (key == GLFW_KEY_SPACE) {
        sInput.keyPressed[Ornithopter::eControl::THROTTLE_DOWN] =
            (action == GLFW_PRESS || action == GLFW_REPEAT);
    }
}

// GLFW callback function for mouse position events.
void callbackMousePos(GLFWwindow *window, double x, double y) {
    if (sInput.mouseLeftButtonPressed) {
        Vector2D diff = sInput.mousePressStart - Vector2D(x, y);
        cameraUpdateOrbit(sScene.camera, diff, 0.0f);
        sInput.mousePressStart = Vector2D(x, y);
    }
}

// GLFW callback function for mouse button events.
void callbackMouseButton(GLFWwindow *window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        sInput.mouseLeftButtonPressed = (action == GLFW_PRESS || action == GLFW_REPEAT);

        double x, y;
        glfwGetCursorPos(window, &x, &y);
        sInput.mousePressStart = Vector2D(x, y);
    }
}

// GLFW callback function for mouse scroll events.
void callbackMouseScroll(GLFWwindow *window, double xoffset, double yoffset) {
    cameraUpdateOrbit(sScene.camera, {0, 0}, -sScene.zoomSpeedMultiplier * yoffset);
}

// GLFW callback function for window resize event.
void callbackWindowResize(GLFWwindow *window, int width, int height) {
    glViewport(0, 0, width, height);
    sScene.camera.width = width;
    sScene.camera.height = height;
}

// Function to setup and initialize the whole scene.
void sceneInit(float width, float height) {
    sScene.ground = groundCreate("assets/ground/ground.obj");
    sScene.ornithopter =
        ornithopterLoad("assets/ornithopter/ornithoper.obj",
                        groundDisplacement(sScene.ground.waveParamsVec, {0.0f, 0.0f}));
    sScene.renderMode = eRenderMode::COLOR;

    // Initialize camera.
    sScene.camera =
        cameraCreate(width, height, to_radians(45.0f), 0.01f, 500.0f, {12.0f, 4.0f, -12.0f});
    sScene.cameraFollowOrnithopter = true;
    sScene.zoomSpeedMultiplier = 0.05f;

    // Load shader from file.
    sScene.shaderColor = shaderLoad("shader/default.vert", "shader/color.frag");
    sScene.shaderNormal = shaderLoad("shader/default.vert", "shader/normal.frag");
}

// Function to move and update objects in scene.
void sceneUpdate(float dt) {
    ornithopterMove(sScene.ornithopter, sScene.ground, sInput.keyPressed, dt);

    if (sScene.cameraFollowOrnithopter) {
        sScene.camera.lookAt = sScene.ornithopter.position + Vector3D{0.0f, 1.0f, 0.0f};
    }
}

// Function to render all objects in the scene using their diffuse colors or their normals.
void renderColor(ShaderProgram &shader, bool renderNormal) {
    // Setup camera and model matrices.
    Matrix4D proj = cameraProjection(sScene.camera);
    Matrix4D view = cameraView(sScene.camera);
    glUseProgram(shader.id);
    shaderUniform(shader, "uProj", proj);
    shaderUniform(shader, "uView", view);
    shaderUniform(shader, "uModel", sScene.ornithopter.transformation);
    if (renderNormal) {
        shaderUniform(shader, "uViewPos", sScene.camera.position);
        shaderUniform(shader, "uIsGround", false);
    }

    // Render ornithopter.
    for (unsigned int i = 0; i < sScene.ornithopter.partModel.size(); i++) {
        auto &model = sScene.ornithopter.partModel[i];
        auto &transform = sScene.ornithopter.partTransformations[i];
        glBindVertexArray(model.mesh.vao);

        shaderUniform(shader, "uModel", sScene.ornithopter.transformation * transform);

        for (auto &material : model.material) {
            if (!renderNormal) {
                // Set material properties.
                shaderUniform(shader, "uMaterial.diffuse", material.diffuse);
            }

            glDrawElements(GL_TRIANGLES, material.indexCount, GL_UNSIGNED_INT,
                           (const void *)(material.indexOffset * sizeof(unsigned int)));
        }
    }

    // Render ground.
    auto &model = sScene.ground.model;
    shaderUniform(shader, "uModel", Matrix4D::identity());

    glBindVertexArray(model.mesh.vao);
    for (auto &material : model.material) {
        if (!renderNormal) {
            // Set material properties.
            shaderUniform(shader, "uMaterial.diffuse", material.diffuse);
        } else {
            shaderUniform(shader, "uIsGround", true);
        }
        glDrawElements(GL_TRIANGLES, material.indexCount, GL_UNSIGNED_INT,
                       (const void *)(material.indexOffset * sizeof(unsigned int)));
    }

    // Cleanup opengl state.
    glBindVertexArray(0);
    glUseProgram(0);
}

// Function to draw all objects in the scene.
void sceneDraw() {
    // Clear the background, its a light blue.
    glClearColor(135.0 / 255, 206.0 / 255, 235.0 / 255, 1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Render scene
    {
        if (sScene.renderMode == eRenderMode::COLOR) {
            renderColor(sScene.shaderColor, false);
        } else if (sScene.renderMode == eRenderMode::NORMAL) {
            renderColor(sScene.shaderNormal, true);
        }
    }

    // Cleanup OpenGL state.
    glBindVertexArray(0);
    glUseProgram(0);
}

int main(int argc, char **argv) {
    // Create window/context.
    int width = 1280;
    int height = 720;
    GLFWwindow *window =
        windowCreate("Assignment 4 - Shader programming, Lighting and Materials", width, height);
    if (!window) {
        return EXIT_FAILURE;
    }

    // Set window callbacks.
    glfwSetKeyCallback(window, callbackKey);
    glfwSetCursorPosCallback(window, callbackMousePos);
    glfwSetMouseButtonCallback(window, callbackMouseButton);
    glfwSetScrollCallback(window, callbackMouseScroll);
    glfwSetFramebufferSizeCallback(window, callbackWindowResize);

    // Init OpenGL.
    glEnable(GL_DEPTH_TEST);

    // Setup scene.
    sceneInit(width, height);

    // Main loop.
    double timeStamp = glfwGetTime();
    double timeStampNew = 0.0;

    while (!glfwWindowShouldClose(window)) {
        // Poll and process input and window events.
        glfwPollEvents();

        // Update camera and model matrices.
        timeStampNew = glfwGetTime();
        sceneUpdate(timeStampNew - timeStamp);
        timeStamp = timeStampNew;

        // Draw all objects in the scene.
        sceneDraw();

        // Swap front and back buffer.
        glfwSwapBuffers(window);
    }

    // Cleanup — delete OpenGL shader and buffers.
    shaderDelete(sScene.shaderColor);
    shaderDelete(sScene.shaderNormal);
    ornithopterDelete(sScene.ornithopter);
    groundDelete(sScene.ground);

    // Cleanup GLFW/GL context.
    windowDelete(window);

    return EXIT_SUCCESS;
}
