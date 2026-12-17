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
    static constexpr bool isWing(ePart part) { return isLeftWing(part) || isRightWing(part); };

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
    enum eWingState { CLOSED, SWINGING_OUT, FLIPPING, FLAPPING, WING_STATE_COUNT };

    eState state = POWERING_ON;

    struct WingAnimation {
        eWingState state = CLOSED;

        // First, the 'parked back' wings swing out to the sides. This is
        // mostly a rotation around the Y axis (the wing's yaw goes to +-90
        // degree), at the same time the wings turn flat (their pitch goes to 0
        // and their roll to 180 degree, they are still upside down). swingOut
        // tracks the progress of this phase (0 to 1).
        float swingOut = 0.0f;
        float swingOutTime = 2.5f; // in seconds

        // Then the wings flip 180 degree around their long axis, so their top
        // side faces up. flipping tracks the progress of this phase (0 to 1).
        float flipping = 0.0f;
        float flippingTime = 1.5f; // in seconds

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

    // The model has only one wing ('wing_reference'), which all 8 wings share. It is a
    // right wing pointing backwards (-Z) and lying flat, its ball joint is (almost) at the
    // origin. A WingPlacement puts it in place of one wing, with the ball in the wing's socket
    // on the body (hinge):
    //   T(hinge) * Rz(flap) * Ry(yaw) * Rx(pitch) * Rz(roll) * S(+-scale, scale, scale) * T(-c)
    // with c the centre of the ball joint. The left wings are mirror images of the right ones
    // (negative scale in x) and the bottom wings are larger. yaw, pitch and roll describe the
    // parked wing, which is upside down (roll of about 180 degree).
    static inline const Vector3D wingBallCenter = {-0.013f, -0.021f, -0.069f};
    struct WingPlacement {
        Vector3D hinge;
        float scale;
        bool mirrored;
        float yaw;
        float pitch;
        float roll;
    };
    std::unordered_map<ePart, WingPlacement> wingPlacements{};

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
