#include <array>
#include <cstdlib>
#include <iostream>

#include "ground.h"
#include "light.h"
#include "mygl/camera.h"
#include "mygl/cube_map.h"
#include "mygl/geometry.h"
#include "mygl/mesh.h"
#include "mygl/shader.h"
#include "ornithopter.h"

// Render modes, cycled with the R key.
enum eRenderMode {
    COLOR = 0,   // render diffuse colors
    NORMAL,      // render normals
    BLINN_PHONG, // render blinn phong
    MODE_COUNT
};

// Directional light definition.
// The day light comes from the sun of the day sky box (25.7 deg above the horizon). The direction
// keeps the length sqrt(3) of {-1, -1, -1}, since the shader uses it unnormalized for the diffuse
// term, so the brightness stays the same.
const LightDirectional lightDay = {
    {-0.717f, -0.750f, -1.387f}, {0.2f, 0.2f, 0.2f}, {0.7f, 0.7f, 0.7f}};
const LightDirectional lightNight = {{-1.0f, -1.0f, -1.0f}, {0.1f, 0.1f, 0.2f}, {0.2f, 0.2f, 0.3f}};

// Images of the six cube map faces in the order +x, -x, +y, -y, +z, -z. The day and the night
// have their own sky box (Task 2).
const std::array<std::string, 6> cubeMapTexturesDay = {
    "assets/skybox/desert_day/px.jpg", "assets/skybox/desert_day/nx.jpg",
    "assets/skybox/desert_day/py.jpg", "assets/skybox/desert_day/ny.jpg",
    "assets/skybox/desert_day/pz.jpg", "assets/skybox/desert_day/nz.jpg"};
const std::array<std::string, 6> cubeMapTexturesNight = {
    "assets/skybox/desert_night/px.jpg", "assets/skybox/desert_night/nx.jpg",
    "assets/skybox/desert_night/py.jpg", "assets/skybox/desert_night/ny.jpg",
    "assets/skybox/desert_night/pz.jpg", "assets/skybox/desert_night/nz.jpg"};

// Struct holding all necessary state variables for scene.
struct {
    bool cameraFollowOrnithopter;
    float zoomSpeedMultiplier;
    float worldTimer;
    float blinkTimer;
    eRenderMode renderMode;
    bool isDay;
    bool pause;

    // Camera
    Camera camera;

    // Lights
    LightDirectional lightSun;
    LightSpot lightSpots[3];

    // Game objects
    Ground ground;
    Ornithopter ornithopter;

    // TODO Task (2): Add the sky boxes for day and night.

    // Shader
    ShaderProgram shaderColor;
    ShaderProgram shaderNormal;
    ShaderProgram shaderBlinnPhong;

} sScene;

// Struct holding all state variables for input.
struct {
    bool mouseLeftButtonPressed = false;
    Vector2D mousePressStart;
    bool keyPressed[Ornithopter::eControl::CONTROL_COUNT] = {false, false, false, false,
                                                             false, false, false, false};
} sInput;

// Toggle day and night light.
void setDay(bool isDay) {
    sScene.lightSun = isDay ? lightDay : lightNight;
    sScene.isDay = isDay;
}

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

    // Night light setting
    if (key == GLFW_KEY_N && action == GLFW_PRESS) {
        setDay(false);
    }

    // Day light setting
    if (key == GLFW_KEY_M && action == GLFW_PRESS) {
        setDay(true);
    }

    // Toggle Ornithopter lights
    if (key == GLFW_KEY_L && action == GLFW_PRESS) {
        sScene.lightSpots[0].enabled = !sScene.lightSpots[0].enabled;
        sScene.lightSpots[1].enabled = !sScene.lightSpots[1].enabled;
    }

    // Pause the animations.
    if (key == GLFW_KEY_B && action == GLFW_PRESS) {
        sScene.pause = !sScene.pause;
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
        ornithopterLoad("assets/ornithopter/ornithopter.obj",
                        groundDisplacement(sScene.ground.waveParamsVec, {0.0f, 0.0f}));
    sScene.worldTimer = 0.0;
    sScene.blinkTimer = 0.0;
    sScene.renderMode = eRenderMode::BLINN_PHONG;
    sScene.pause = false;

    // Initialize camera.
    sScene.camera =
        cameraCreate(width, height, to_radians(45.0f), 0.01f, 500.0f, {12.0f, 4.0f, -12.0f});
    sScene.cameraFollowOrnithopter = true;
    sScene.zoomSpeedMultiplier = 0.05f;

    Vector3D spotlightDir = normalize(Vector3D(0.0, -1.0, 1.0));
    Vector3D strobeDir = normalize(Vector3D(0.0, 1.0, 0.0));

    // Light positions and strength: see for examples:
    // https://learnopengl.com/Lighting/Light-casters
    sScene.lightSpots[0] = {.position = {0.48, 0.53, 2.8},
                            .direction = spotlightDir,
                            .color = {1.0, 1.0, 1.0},
                            .constant = 1.0,
                            .linear = 0.02,
                            .quadratic = 0.003,
                            .cutoff = to_radians(30.0f)};
    sScene.lightSpots[1] = {.position = {-0.48, 0.53, 2.8},
                            .direction = spotlightDir,
                            .color = {1.0, 1.0, 1.0},
                            .constant = 1.0,
                            .linear = 0.02,
                            .quadratic = 0.003,
                            .cutoff = to_radians(30.0f)};
    sScene.lightSpots[2] = {.position = {0.0, 2.1, -6.94},
                            .direction = strobeDir,
                            .color = {1.0, 0.2, 0.2},
                            .constant = 1.0,
                            .linear = 0.1,
                            .quadratic = 0.07,
                            .cutoff = to_radians(90.0f)};

    setDay(false);

    // TODO Task (2): Load the sky boxes (see src/mygl/cube_map.h).

    // Load shader from file.
    sScene.shaderColor = shaderLoad("shader/default.vert", "shader/color.frag");
    sScene.shaderNormal = shaderLoad("shader/default.vert", "shader/normal.frag");
    sScene.shaderBlinnPhong = shaderLoad("shader/default.vert", "shader/blinn_phong.frag");
    // TODO Task (2): Load the shader for the sky box.
}

// Function to move and update objects in scene.
void sceneUpdate(float dt) {
    ornithopterMove(sScene.ornithopter, sScene.ground, sInput.keyPressed, dt);

    // Timer keeping track of the time since simulation start. Used for the sand worm animation.
    sScene.worldTimer += dt;

    // Timer for the blinking animation.
    sScene.blinkTimer += dt;
    if (sScene.blinkTimer > 0.5f) {
        sScene.blinkTimer -= 0.5f;
        sScene.lightSpots[2].enabled = !sScene.lightSpots[2].enabled;
        sScene.ornithopter.partModel[Ornithopter::STROBE].material[0].emission =
            sScene.lightSpots[2].enabled ? Vector3D(1.0, 0.0, 0.0) : Vector3D(0.0, 0.0, 0.0);
    };

    sScene.ornithopter.partModel[Ornithopter::HEADLIGHTS].material[0].emission =
        sScene.lightSpots[0].enabled ? Vector3D(1.0, 1.0, 1.0) : Vector3D(0.0, 0.0, 0.0);

    if (sScene.cameraFollowOrnithopter) {
        sScene.camera.lookAt = sScene.ornithopter.position + Vector3D{0.0f, 1.0f, 0.0f};
    }
}

// Function to set the light uniforms.
void setLights(ShaderProgram &shader) {
    // Set light directional source.
    shaderUniform(shader, "uLightSun.direction", sScene.lightSun.direction);
    shaderUniform(shader, "uLightSun.ambient", sScene.lightSun.ambient);
    shaderUniform(shader, "uLightSun.color", sScene.lightSun.color);

    // Set ornithopter's spot lights.
    for (int i = 0; i < 3; i++) {
        std::string light = "uLightSpots[" + std::to_string(i) + "]";
        Vector4D pos = sScene.ornithopter.transformation * Vector4D(sScene.lightSpots[i].position);
        Vector4D dir = sScene.ornithopter.rotation * Vector4D(sScene.lightSpots[i].direction);
        shaderUniform(shader, light + ".position", Vector3D{pos.x, pos.y, pos.z});
        shaderUniform(shader, light + ".direction", Vector3D{dir.x, dir.y, dir.z});
        shaderUniform(shader, light + ".color", sScene.lightSpots[i].color);
        shaderUniform(shader, light + ".constant", sScene.lightSpots[i].constant);
        shaderUniform(shader, light + ".linear", sScene.lightSpots[i].linear);
        shaderUniform(shader, light + ".quadratic", sScene.lightSpots[i].quadratic);
        shaderUniform(shader, light + ".cutoff", sScene.lightSpots[i].cutoff);
        shaderUniform(shader, light + ".enabled", sScene.lightSpots[i].enabled);
    }
}

void setMaterial(ShaderProgram &shader, Material &material) {
    // Set material properties.
    shaderUniform(shader, "uMaterial.emission", material.emission);
    shaderUniform(shader, "uMaterial.ambient", material.ambient);
    shaderUniform(shader, "uMaterial.diffuse", material.diffuse);
    shaderUniform(shader, "uMaterial.specular", material.specular);
    shaderUniform(shader, "uMaterial.shininess", material.shininess);

    // TODO Task (1): Bind the material's texture maps and set the corresponding uniforms.
}

// Function to render all objects in the scene using the blinn-phong shading model.
void renderBlinnPhong(ShaderProgram &shader) {
    // Setup camera and model matrices.
    Matrix4D proj = cameraProjection(sScene.camera);
    Matrix4D view = cameraView(sScene.camera);
    glUseProgram(shader.id);
    shaderUniform(shader, "uProj", proj);
    shaderUniform(shader, "uView", view);
    shaderUniform(shader, "uModel", sScene.ornithopter.transformation);
    shaderUniform(shader, "uViewPos", sScene.camera.position);
    shaderUniform(shader, "uTimeWorld", sScene.worldTimer);
    shaderUniform(shader, "uIsGround", false);
    // Set light uniforms.
    setLights(shader);

    // TODO Task (3): Bind the cube map of the current time of day for the environment mapping.
    // TODO Task (4): Tell the shader whether it is day or night (emission map only at night).

    // Render ornithopter.
    for (unsigned int i = 0; i < sScene.ornithopter.partModel.size(); i++) {
        auto &model = sScene.ornithopter.partModel[i];
        auto &transform = sScene.ornithopter.partTransformations[i];
        glBindVertexArray(model.mesh.vao);

        shaderUniform(shader, "uModel", sScene.ornithopter.transformation * transform);

        for (auto &material : model.material) {
            setMaterial(shader, material);
            glDrawElements(GL_TRIANGLES, material.indexCount, GL_UNSIGNED_INT,
                           (const void *)(material.indexOffset * sizeof(unsigned int)));
        }
    }

    // Render ground.
    shaderUniform(shader, "uModel", Matrix4D::identity());
    shaderUniform(shader, "uIsGround", true);
    auto &model = sScene.ground.model;
    glBindVertexArray(model.mesh.vao);
    for (auto &material : model.material) {
        /* set material properties */
        setMaterial(shader, material);
        glDrawElements(GL_TRIANGLES, material.indexCount, GL_UNSIGNED_INT,
                       (const void *)(material.indexOffset * sizeof(unsigned int)));
    }

    // Cleanup opengl state.
    glBindVertexArray(0);
    glUseProgram(0);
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
    shaderUniform(shader, "uTimeWorld", sScene.worldTimer);
    shaderUniform(shader, "uIsGround", false);
    if (renderNormal) {
        shaderUniform(shader, "uViewPos", sScene.camera.position);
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
    shaderUniform(shader, "uIsGround", true);

    glBindVertexArray(model.mesh.vao);
    for (auto &material : model.material) {
        if (!renderNormal) {
            // Set material properties.
            shaderUniform(shader, "uMaterial.diffuse", material.diffuse);
        }
        glDrawElements(GL_TRIANGLES, material.indexCount, GL_UNSIGNED_INT,
                       (const void *)(material.indexOffset * sizeof(unsigned int)));
    }

    // Cleanup opengl state.
    glBindVertexArray(0);
    glUseProgram(0);
}

// TODO Task (2): Write a function to render the sky box of the current time of day.

// Function to draw all objects in the scene.
void sceneDraw() {
    // Clear framebuffer color.
    if (sScene.isDay) {
        glClearColor(135.0 / 255, 206.0 / 255, 235.0 / 255, 1.0);
    } else {
        glClearColor(0.2, 0.2, 0.3, 1.0);
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Render scene
    {
        if (sScene.renderMode == eRenderMode::COLOR) {
            renderColor(sScene.shaderColor, false);
        } else if (sScene.renderMode == eRenderMode::NORMAL) {
            renderColor(sScene.shaderNormal, true);
        } else if (sScene.renderMode == eRenderMode::BLINN_PHONG) {
            renderBlinnPhong(sScene.shaderBlinnPhong);
        }

        // TODO Task (2): Render the sky box.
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
        windowCreate("Assignment 5 - Texturing, Skybox and Environment Mapping", width, height);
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

    // Show an empty window while the scene loads (otherwise it shows old screen content).
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glfwSwapBuffers(window);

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
        sceneUpdate(sScene.pause ? 0.0f : static_cast<float>(timeStampNew - timeStamp));
        timeStamp = timeStampNew;

        // Draw all objects in the scene.
        sceneDraw();

        // Swap front and back buffer.
        glfwSwapBuffers(window);
    }

    // Cleanup — delete OpenGL shader and buffers.
    shaderDelete(sScene.shaderColor);
    shaderDelete(sScene.shaderNormal);
    shaderDelete(sScene.shaderBlinnPhong);
    ornithopterDelete(sScene.ornithopter);
    groundDelete(sScene.ground);

    // Cleanup GLFW/GL context.
    windowDelete(window);

    return EXIT_SUCCESS;
}
