#include <cmath>
#include <cstdlib>
#include <string>

#include "ground.h"
#include "math/vector3d.h"
#include "mygl/camera.h"
#include "mygl/mesh.h"
#include "mygl/model.h"
#include "mygl/shader.h"
#include "ornithopter.h"

// Number of Gaussian bumps forming the sandworm (must match default.vert).
#define WORM_POINTS 30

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
    BLINN_PHONG,
    MODE_COUNT
};

struct DirLight {
    Vector3D direction, ambient, diffuse, specular;
};

#define NUM_SPOT_LIGHTS 3

struct SpotLight {
    Vector3D localPosition; // position in the ornithopters object space
    Vector3D position, color;
    float constant, linear, quadratic;
    // cone shaped light
    Vector3D localDirection, direction;
    float angle;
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
    ShaderProgram shaderBlinnPhong;

    // Worm: Gaussian bumps from head (0) to tail (WORM_POINTS - 1)
    float wormTime;
    Vector3D wormPoint[WORM_POINTS]; // x, z = position on the path, y = bump amplitude A
    float wormWidth[WORM_POINTS];    // Gaussian width sigma

    // Lighting
    DirLight sunLight, moonLight;
    bool isNight;

    // point lights
    SpotLight pointLights[NUM_SPOT_LIGHTS];
    bool lightsOn;
    // red light flashing/strobing
    float strobeTime;
    bool strobeOn;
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

    // Toggle night mode
    if (key == GLFW_KEY_N && action == GLFW_PRESS) {
        sScene.isNight = !sScene.isNight;
    }

    // Toggle ornithopter lights
    if (key == GLFW_KEY_L && action == GLFW_PRESS) {
        sScene.lightsOn = !sScene.lightsOn;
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
    sScene.shaderBlinnPhong = shaderLoad("shader/default.vert", "shader/blinn_phong.frag");

    // Init sandworm.
    // Bump positions are filled in on the first sceneUpdate.
    sScene.wormTime = 0.0f;

    // Init lighting.
    sScene.sunLight = {
        {-0.6f, -0.5f, -0.6f}, // direction: low sun (~35° elevation)
        {0.20f, 0.17f, 0.08f}, // ambient (× diffuse colour): dark, warm shadows
        {1.6f, 1.55f, 1.4f},   // diffuse: bright, slightly warm
        {1.0f, 1.0f, 1.0f},    // specular
    };
    sScene.moonLight = {
        {0.6f, -0.4f, 0.5f},   // direction
        {0.18f, 0.18f, 0.30f}, // ambient: carries most of the night look, bluish
        {0.45f, 0.50f, 0.75f}, // diffuse: barely visible
        {0.50f, 0.50f, 0.65f}, // specular
    };
    sScene.isNight = false;
    sScene.lightsOn = true;

    // strobe tail light
    sScene.strobeTime = 0.0f;
    sScene.strobeOn = false;

    // Information for the location of the spot lights of the ornithopter (Task 4, 5, 6):
    // two front lights at:
    // position = {0.46, 0.56, 2.95}
    // position = {-0.46, 0.56, 2.95}
    // and one red light at the tail:
    // position = {0.0, 2.29, -7.75}

    // init point lights
    sScene.pointLights[0] = {
        .localPosition = {0.46, 0.56, 2.95},
        .position = {0},
        .color = {1.0f, 1.0f, 1.0f},
        .constant = 1.0f,
        .linear = 0.10f,
        .quadratic = 0.001f,
        .localDirection = {0.0f, -0.6f, 1.0f},
        .direction = {0},
        .angle = 0.3f,
    };
    sScene.pointLights[1] = {
        .localPosition = {-0.46, 0.56, 2.95},
        .position = {0},
        .color = {1.0f, 1.0f, 1.0f},
        .constant = 1.0f,
        .linear = 0.10f,
        .quadratic = 0.001f,
        .localDirection = {0.0f, -0.6f, 1.0f},
        .direction = {0},
        .angle = 0.3f,
    };
    sScene.pointLights[2] = {
        .localPosition = {0.0, 2.29, -7.75},
        .position = {0},
        .color = {1.0f, 0.0f, 0.0f},
        .constant = 1.0f,
        .linear = 0.09f,
        .quadratic = 0.032f,
        .localDirection = {0.0f, 1.0f, 0.0f},
        .direction = {0},
        .angle = M_PI, // we decided that the tail light should be not bound by
                       // a cone
    };
}

// Function to move and update objects in scene.
void sceneUpdate(float dt) {
    ornithopterMove(sScene.ornithopter, sScene.ground, sInput.keyPressed, dt);

    if (sScene.cameraFollowOrnithopter) {
        sScene.camera.lookAt = sScene.ornithopter.position + Vector3D{0.0f, 1.0f, 0.0f};
    }

    // Sandworm: WORM_POINTS Gaussian bumps along the closed path
    // r(theta) = R + a1 sin(3 theta) + a2 cos(2 theta + phi), head first.
    const float baseRadius = 20.0f;  // R
    const float bulge1 = 7.0f;       // a1, 3 bulges
    const float bulge2 = 4.0f;       // a2, 2 bulges -> makes it irregular
    const float angularSpeed = 0.3f; // omega
    const float bodyAngle = 0.9f;    // worm length as angle on the path (~18 units)
    const float headHeight = 2.5f, tailHeight = 0.8f; // visible height of the body
    const float headWidth = 2.5f, tailWidth = 1.2f;   // Gaussian sigma

    sScene.wormTime += dt;
    float headAngle = angularSpeed * sScene.wormTime;
    float spacing = bodyAngle / (WORM_POINTS - 1);

    Vector3D prev;
    for (int i = 0; i < WORM_POINTS; i++) {
        float theta = headAngle - spacing * i; // trailing points lag behind the head
        float s = i / float(WORM_POINTS - 1);  // 0 = head, 1 = tail
        float r = baseRadius + bulge1 * std::sin(3.0f * theta) + bulge2 * std::cos(2.0f * theta + 1.0f);
        Vector3D pos = {r * std::cos(theta), 0.0f, r * std::sin(theta)};

        // diving: 0 = mostly submerged, 1 = fully out; travels along the body as a wave
        float dive = 0.5f + 0.5f * std::sin(3.0f * theta);
        float height = (headHeight + (tailHeight - headHeight) * s) * (0.3f + 0.7f * dive);
        float sigma = headWidth + (tailWidth - headWidth) * s;

        // Neighbouring bumps overlap and add up. A row of Gaussians with distance `step`
        // sums to about A * sigma * sqrt(pi) / step, so scale A to get the wanted height.
        float step = (i == 0) ? r * spacing : length(pos - prev);
        float amplitude = height * step / (sigma * std::sqrt(float(M_PI)));
        prev = pos;

        sScene.wormPoint[i] = {pos.x, amplitude, pos.z};
        sScene.wormWidth[i] = sigma;
    }

    // point light positions
    for (auto &light : sScene.pointLights) {
        Vector4D p = sScene.ornithopter.transformation * Vector4D(light.localPosition, 1.0f);
        Vector4D d = sScene.ornithopter.rotation * Vector4D(light.localDirection, 0.0f);
        light.position = {p.x, p.y, p.z};
        light.direction = {d.x, d.y, d.z};
    }
    // strobe the red light
    sScene.strobeTime += dt;
    sScene.strobeOn =
        std::fmod(sScene.strobeTime, 1.0f) < 0.1f; // flash the red tail light for 0.1s every second
    sScene.pointLights[2].color =
        sScene.strobeOn ? Vector3D{1.0f, 0.0f, 0.0f} : Vector3D{0.0f, 0.0f, 0.0f};
}

// Uploads the material properties needed by the given render mode.
void setMaterialUniforms(ShaderProgram &shader, const Material &m, eRenderMode mode) {
    bool isStrobe = m.name == "strobe_material";
    bool emitting = sScene.lightsOn && (!isStrobe || sScene.strobeOn);
    if (mode == eRenderMode::COLOR) {
        shaderUniform(shader, "uMaterial.diffuse", m.diffuse);
    } else if (mode == eRenderMode::BLINN_PHONG) {
        shaderUniform(shader, "uMaterial.emission",
                      emitting ? m.emission : Vector3D{0.0f, 0.0f, 0.0f});
        shaderUniform(shader, "uMaterial.ambient", m.ambient);
        shaderUniform(shader, "uMaterial.diffuse", m.diffuse);
        shaderUniform(shader, "uMaterial.specular", m.specular);
        shaderUniform(shader, "uMaterial.shininess", m.shininess);
    }
    // NORMAL mode needs no material.
}

// Function to render all objects in the scene using their diffuse colors or their normals.
void renderScene(ShaderProgram &shader, eRenderMode mode) {
    // Setup camera and model matrices.
    Matrix4D proj = cameraProjection(sScene.camera);
    Matrix4D view = cameraView(sScene.camera);
    glUseProgram(shader.id);
    shaderUniform(shader, "uProj", proj);
    shaderUniform(shader, "uView", view);
    // Sandworm bumps
    for (int i = 0; i < WORM_POINTS; i++) {
        std::string idx = "[" + std::to_string(i) + "]";
        shaderUniform(shader, "uWormPoint" + idx, sScene.wormPoint[i]);
        shaderUniform(shader, "uWormWidth" + idx, sScene.wormWidth[i]);
    }

    if (mode != eRenderMode::COLOR) {
        shaderUniform(shader, "uViewPos", sScene.camera.position);
    }

    if (mode == eRenderMode::BLINN_PHONG) {
        const DirLight &light = sScene.isNight ? sScene.moonLight : sScene.sunLight;
        shaderUniform(shader, "uDirLight.direction", light.direction);
        shaderUniform(shader, "uDirLight.ambient", light.ambient);
        shaderUniform(shader, "uDirLight.diffuse", light.diffuse);
        shaderUniform(shader, "uDirLight.specular", light.specular);
        shaderUniform(shader, "uLightsOn", sScene.lightsOn);
        for (int i = 0; i < NUM_SPOT_LIGHTS; i++) {
            const auto &pointLight = sScene.pointLights[i];
            std::string base = "uSpotLights[" + std::to_string(i) + "]";
            shaderUniform(shader, base + ".position", pointLight.position);
            shaderUniform(shader, base + ".color", pointLight.color);
            shaderUniform(shader, base + ".constant", pointLight.constant);
            shaderUniform(shader, base + ".linear", pointLight.linear);
            shaderUniform(shader, base + ".quadratic", pointLight.quadratic);
            shaderUniform(shader, base + ".direction", pointLight.direction);
            shaderUniform(shader, base + ".angle", pointLight.angle);
        }
    }

    // ornithopter must not be displaced by the worm.
    shaderUniform(shader, "uIsGround", false);

    // Render ornithopter.
    for (unsigned int i = 0; i < sScene.ornithopter.partModel.size(); i++) {
        auto &model = sScene.ornithopter.partModel[i];
        auto &transform = sScene.ornithopter.partTransformations[i];
        glBindVertexArray(model.mesh.vao);

        shaderUniform(shader, "uModel", sScene.ornithopter.transformation * transform);

        for (auto &material : model.material) {
            setMaterialUniforms(shader, material, mode);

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
        setMaterialUniforms(shader, material, mode);
        glDrawElements(GL_TRIANGLES, material.indexCount, GL_UNSIGNED_INT,
                       (const void *)(material.indexOffset * sizeof(unsigned int)));
    }

    // Cleanup opengl state.
    glBindVertexArray(0);
    glUseProgram(0);
}

// Function to draw all objects in the scene.
void sceneDraw() {
    // Clear the background: light blue during day, deep night blue at night.
    if (sScene.isNight) {
        glClearColor(0.05f, 0.06f, 0.12f, 1.0f);
    } else {
        glClearColor(135.0 / 255, 206.0 / 255, 235.0 / 255, 1.0);
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Render scene
    ShaderProgram *shader = &sScene.shaderColor;
    if (sScene.renderMode == eRenderMode::NORMAL) {
        shader = &sScene.shaderNormal;
    } else if (sScene.renderMode == eRenderMode::BLINN_PHONG) {
        shader = &sScene.shaderBlinnPhong;
    }
    renderScene(*shader, sScene.renderMode);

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
    shaderDelete(sScene.shaderBlinnPhong);
    ornithopterDelete(sScene.ornithopter);
    groundDelete(sScene.ground);

    // Cleanup GLFW/GL context.
    windowDelete(window);

    return EXIT_SUCCESS;
}
