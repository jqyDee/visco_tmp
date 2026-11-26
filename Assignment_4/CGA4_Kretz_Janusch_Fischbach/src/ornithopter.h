#pragma once

#include "ground.h"
#include "mygl/base.h"
#include "mygl/mesh.h"
#include "mygl/model.h"

#include <unordered_map>
#include <vector>

struct Ornithopter {
    enum eControl {
        PITCH_DOWN = 0,
        PITCH_UP,
        YAW_LEFT,
        YAW_RIGHT,
        ROLL_LEFT,
        ROLL_RIGHT,
        THROTTLE_UP,
        THROTTLE_DOWN,
        CONTROL_COUNT
    };

    enum ePart {
        BODY = 0, // BODY replaces COCKPIT, TAIL_BOOM, SUPPORT_STRUCT, LANDING_PLATE
        WING_LEFT_FRONT_BOTTOM,
        WING_LEFT_FRONT_TOP,
        WING_LEFT_REAR_BOTTOM,
        WING_LEFT_REAR_TOP,
        WING_RIGHT_FRONT_BOTTOM,
        WING_RIGHT_FRONT_TOP,
        WING_RIGHT_REAR_BOTTOM,
        WING_RIGHT_REAR_TOP,
        HEADLIGHTS,
        STROBE,
        PART_COUNT
    };

    static constexpr ePart ePartWings[8] = {
        WING_LEFT_FRONT_TOP,  WING_LEFT_FRONT_BOTTOM,  WING_LEFT_REAR_TOP,  WING_LEFT_REAR_BOTTOM,
        WING_RIGHT_FRONT_TOP, WING_RIGHT_FRONT_BOTTOM, WING_RIGHT_REAR_TOP, WING_RIGHT_REAR_BOTTOM};

    // Sometimes we need to determine if a wing is on the left side or right side,
    // top or bottom, ... To do this we use these functions.
    static constexpr bool isLeftWing(ePart wing) {
        return wing == ePart::WING_LEFT_FRONT_BOTTOM || wing == ePart::WING_LEFT_FRONT_TOP ||
               wing == ePart::WING_LEFT_REAR_BOTTOM || wing == ePart::WING_LEFT_REAR_TOP;
    };
    static constexpr bool isRightWing(ePart wing) {
        return wing == ePart::WING_RIGHT_FRONT_BOTTOM || wing == ePart::WING_RIGHT_FRONT_TOP ||
               wing == ePart::WING_RIGHT_REAR_BOTTOM || wing == ePart::WING_RIGHT_REAR_TOP;
    };
    static constexpr bool isTopWing(ePart wing) {
        return wing == ePart::WING_LEFT_FRONT_TOP || wing == ePart::WING_LEFT_REAR_TOP ||
               wing == ePart::WING_RIGHT_FRONT_TOP || wing == ePart::WING_RIGHT_REAR_TOP;
    };
    static constexpr bool isBottomWing(ePart wing) {
        return wing == ePart::WING_LEFT_FRONT_BOTTOM || wing == ePart::WING_LEFT_REAR_BOTTOM ||
               wing == ePart::WING_RIGHT_FRONT_BOTTOM || wing == ePart::WING_RIGHT_REAR_BOTTOM;
    };

    // State machine for overall flight phase and wing setup sequence.
    enum eState { POWERING_ON, ELEVATING, FLYING, STATE_COUNT };
    enum eWingState {
        CLOSED,
        ROTATING_AROUND_Y,
        ROTATED_AROUND_Y,
        ROTATING_AROUND_X,
        ROTATED_AROUND_X,
        FLAPPING,
        WING_STATE_COUNT
    };

    eState state = POWERING_ON;

    struct WingAnimation {
        eWingState state = CLOSED;

        // First part of the animation is to bring the 'parked back' wings to the
        // side. This is a rotation around the Y axis.
        float angleYClosed = to_radians(16.0f);
        float angleYOpened = to_radians(90.0f);
        float angleY = to_radians(16.0f);
        float speedY = to_radians(30.0f);

        // Afterwards we need to flip them 180 degree around the X axis since
        // they are upside down.
        float angleX = 0.0f;
        float angleXOpened = to_radians(180.0f);
        float speedX = to_radians(120.0f);

        // Then the wings are ready for take-off. The flapping animation is a
        // rotation around the Z axis.
        float angleZMax = to_radians(3.0f);
        float cycleTimeStart = 3.0f;
        float cycleTimeEnd = 0.1f;
        float t = 0.0f;

        // Since the ornithopter is parked on the ground when the application
        // starts, we need to determine when the wings flap enough to elevate the
        // ornithopter off the ground.
        float cycleTimeElevation = cycleTimeEnd * 3.0f;

        // The flapping speed increases over time, meaning the flapping cycle time
        // decreases over time.
        // T(t) = (T_start - T_end) * e^(-0.5*t) + T_end.
        float cycleTime() const {
            return (cycleTimeStart - cycleTimeEnd) * std::exp(-0.5f * t) + cycleTimeEnd;
        }

        // The rotation of the wings during the flapping animation is modelled by a
        // Sinus function: a * sin(2*pi*t/T(t)).
        float angleZ() const {
            return angleZMax * std::sin(2.0f * static_cast<float>(M_PI) * t / cycleTime());
        }
    } wingAnimation;

    // Rotation points around which each wing rotates.
    // These are set when the ornithopter is loaded and are taken from the
    // drawing.
    std::unordered_map<ePart, Vector3D> wingRotationPoints{};

    // Vertical positions for idle (when the ornithopter is still parked on the
    // ground) and initial cruising altitude.
    float positionYIdle;
    float positionYFlying;
    float translationSpeedY = 0.5f;

    // Stores all meshes which are used to compose the ornithopter as well as
    // their respective transformations.
    std::vector<Matrix4D> partTransformations;
    std::vector<Model> partModel;

    Matrix4D transformation = Matrix4D::identity();
    Matrix4D rotation = Matrix4D::identity();
    Vector3D position = {0.0f, 0.0f, 0.0f};
    Vector3D angles = {0.0f, 0.0f, 0.0f};
    float velocity = 10.0f;
    float lift = 3.0f;
};

// Initializes the ornithopter object with all its meshes.
Ornithopter ornithopterLoad(const std::string &filepath, float terrainHeightStart);

// Deletes the given ornithopter object.
void ornithopterDelete(Ornithopter &ornithopter);

// Moves and animates the ornithopter according to the given input.
void ornithopterMove(Ornithopter &ornithopter, const Ground &ground, bool control[], float dt);
