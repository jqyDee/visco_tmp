#include "mygl/base.h"
#include "mygl/geometry.h"
#include "ornithopter.h"
#include <algorithm>
#include <stdexcept>

namespace {

// Places the reference wing as one wing of the ornithopter, see Ornithopter::WingPlacement.
Matrix4D wingTransformation(const Ornithopter::WingPlacement &wing, float yaw, float pitch,
                            float roll, float flap) {
    float scaleX = wing.mirrored ? -wing.scale : wing.scale;
    return Matrix4D::translation(wing.hinge) * Matrix4D::rotationZ(flap) *
           Matrix4D::rotationY(yaw) * Matrix4D::rotationX(pitch) * Matrix4D::rotationZ(roll) *
           Matrix4D::scale(scaleX, wing.scale, wing.scale) *
           Matrix4D::translation(-Ornithopter::wingBallCenter);
}

// Eases an animation in and out: maps 0..1 to 0..1 with zero speed at both ends.
float smoothstep(float x) { return x * x * (3.0f - 2.0f * x); }

} // namespace

Ornithopter ornithopterLoad(const std::string &filepath, float terrainHeightStart) {

    std::vector<Model> models = modelLoad(filepath);

    // body, wing_reference, headlights, strobe
    if (models.size() != 4) {
        throw std::runtime_error("[Ornithopter] number of parts do not match!");
    }
    Ornithopter ornithopter;
    ornithopter.partModel.resize(Ornithopter::ePart::PART_COUNT);
    ornithopter.partTransformations.resize(Ornithopter::ePart::PART_COUNT, Matrix4D::identity());

    for (const auto &obj : models) {
        if (obj.name == "Ornithopter")
            ornithopter.partModel[Ornithopter::BODY] = obj;
        else if (obj.name == "wing_reference")
            // All wings share the same model (and its buffers and textures on the GPU).
            for (auto wing : Ornithopter::ePartWings)
                ornithopter.partModel[wing] = obj;
        else if (obj.name == "headlights")
            ornithopter.partModel[Ornithopter::HEADLIGHTS] = obj;
        else if (obj.name == "strobe")
            ornithopter.partModel[Ornithopter::STROBE] = obj;
        else
            throw std::runtime_error("[Ornithopter] unkown part name: " + obj.name);
    }

    // Placements of the parked left wings (hinge, scale, mirrored, yaw, pitch, roll). The hinges
    // are the centres of the sockets on the body. All wings are parked upside down with the same
    // pitch and roll, only their yaw differs (the front wings fan out more), so that no wings
    // intersect. The right wings are their mirror images.
    const float pitch = to_radians(7.0f);
    const float roll = to_radians(190.0f); // upside down (180) and rolled by 10 degree
    struct {
        Ornithopter::ePart left, right;
        Ornithopter::WingPlacement placement;
    } wings[] = {
        {Ornithopter::WING_LEFT_FRONT_TOP,
         Ornithopter::WING_RIGHT_FRONT_TOP,
         {{0.583f, 2.257f, -0.063f}, 1.0f, true, to_radians(-16.0f), pitch, roll}},
        {Ornithopter::WING_LEFT_REAR_TOP,
         Ornithopter::WING_RIGHT_REAR_TOP,
         {{0.406f, 2.258f, -0.781f}, 1.0f, true, to_radians(-6.0f), pitch, roll}},
        {Ornithopter::WING_LEFT_FRONT_BOTTOM,
         Ornithopter::WING_RIGHT_FRONT_BOTTOM,
         {{0.633f, 1.326f, 0.102f}, 1.137f, true, to_radians(-25.0f), pitch, roll}},
        {Ornithopter::WING_LEFT_REAR_BOTTOM,
         Ornithopter::WING_RIGHT_REAR_BOTTOM,
         {{0.557f, 1.373f, -0.713f}, 1.137f, true, to_radians(-8.0f), pitch, roll}},
    };
    for (const auto &wing : wings) {
        Ornithopter::WingPlacement right = wing.placement;
        right.hinge.x = -right.hinge.x;
        right.mirrored = false;
        right.yaw = -right.yaw;
        right.roll = -right.roll;
        ornithopter.wingPlacements[wing.left] = wing.placement;
        ornithopter.wingPlacements[wing.right] = right;
    }
    for (auto wing : Ornithopter::ePartWings) {
        const auto &placement = ornithopter.wingPlacements[wing];
        ornithopter.partTransformations[wing] =
            wingTransformation(placement, placement.yaw, placement.pitch, placement.roll, 0.0f);
    }

    ornithopter.positionYIdle = terrainHeightStart;
    ornithopter.positionYFlying = terrainHeightStart + 2.0f;
    ornithopter.position.y = terrainHeightStart;

    return ornithopter;
}

void ornithopterDelete(Ornithopter &ornithopter) {
    for (unsigned int i = 0; i < ornithopter.partModel.size(); i++) {
        if (!Ornithopter::isWing(static_cast<Ornithopter::ePart>(i))) {
            modelDelete(ornithopter.partModel[i]);
        }
    }
    // The wings share one model: delete it only once.
    modelDelete(ornithopter.partModel[Ornithopter::ePartWings[0]]);

    ornithopter.partModel.clear();
    ornithopter.partTransformations.clear();
}

void animateWings(Ornithopter &ornithopter, float dt) {
    auto &wa = ornithopter.wingAnimation;

    float flap = 0.0f;
    if (wa.state == Ornithopter::eWingState::CLOSED) {
        wa.state = Ornithopter::eWingState::SWINGING_OUT;
    } else if (wa.state == Ornithopter::eWingState::SWINGING_OUT) {
        // Bring the 'parked back' wings to the sides and turn them flat (still upside down).
        wa.swingOut = std::min(wa.swingOut + dt / wa.swingOutTime, 1.0f);
        if (wa.swingOut >= 1.0f) {
            wa.state = Ornithopter::eWingState::FLIPPING;
        }
    } else if (wa.state == Ornithopter::eWingState::FLIPPING) {
        // Flip the wings around their long axis, so their top side faces up.
        wa.flipping = std::min(wa.flipping + dt / wa.flippingTime, 1.0f);
        if (wa.flipping >= 1.0f) {
            wa.state = Ornithopter::eWingState::FLAPPING;
            wa.t = 0.0f;
        }
    } else if (wa.state == Ornithopter::eWingState::FLAPPING) {
        // Now we are ready to fly, the wings are in the correct position. Start
        // flapping. We start slowly and increase the flapping frequency / decrease
        // the flapping cycle time over time.
        wa.t += dt;
        flap = wa.angleZ();
    }

    float swingOut = smoothstep(wa.swingOut);
    float flipping = smoothstep(wa.flipping);
    for (auto wing : Ornithopter::ePartWings) {
        const auto &placement = ornithopter.wingPlacements[wing];
        // Opened, the wings point straight to the side (yaw +-90 degree) and lie flat. Until
        // they flip, they are upside down (roll +-180 degree, mirrored for the right wings).
        float yawOpened = Ornithopter::isLeftWing(wing) ? to_radians(-90.0f) : to_radians(90.0f);
        float upsideDown = Ornithopter::isLeftWing(wing) ? to_radians(180.0f) : to_radians(-180.0f);
        float yaw = placement.yaw + swingOut * (yawOpened - placement.yaw);
        float pitch = (1.0f - swingOut) * placement.pitch;
        float roll =
            (1.0f - flipping) * upsideDown + (1.0f - swingOut) * (placement.roll - upsideDown);
        // The top and bottom wings flap in opposite directions, the left and right wings
        // symmetrically.
        float sign = Ornithopter::isLeftWing(wing) == Ornithopter::isTopWing(wing) ? -1.0f : 1.0f;
        ornithopter.partTransformations[wing] =
            wingTransformation(placement, yaw, pitch, roll, sign * flap);
    }
}

void ornithopterMove(Ornithopter &ornithopter, const Ground &ground, bool control[], float dt) {
    // First, animate the wings.
    animateWings(ornithopter, dt);
    // Check if the ornithopter is ready to start elevating.
    if (ornithopter.state == Ornithopter::eState::POWERING_ON) {
        if ((ornithopter.wingAnimation.state == Ornithopter::eWingState::FLAPPING) &&
            (ornithopter.wingAnimation.cycleTime() <=
             ornithopter.wingAnimation.cycleTimeElevation)) {
            ornithopter.state = Ornithopter::eState::ELEVATING;
        }
    } else if (ornithopter.state == Ornithopter::eState::ELEVATING) {
        ornithopter.position.y += dt * ornithopter.translationSpeedY;
        if (ornithopter.position.y >= ornithopter.positionYFlying) {
            ornithopter.position.y = ornithopter.positionYFlying;
            ornithopter.state = Ornithopter::eState::FLYING;
        }
    } else if (ornithopter.state == Ornithopter::eState::FLYING) {
        // Now we are flying and the user can change the position using W, A, S,
        // D, SHIFT and SPACE.
        float throttle = +control[Ornithopter::eControl::THROTTLE_UP] -
                         control[Ornithopter::eControl::THROTTLE_DOWN];
        float yaw =
            +control[Ornithopter::eControl::YAW_LEFT] - control[Ornithopter::eControl::YAW_RIGHT];
        float pitch =
            +control[Ornithopter::eControl::PITCH_DOWN] - control[Ornithopter::eControl::PITCH_UP];
        float roll =
            +control[Ornithopter::eControl::ROLL_LEFT] - control[Ornithopter::eControl::ROLL_RIGHT];

        auto up = Vector3D(ornithopter.rotation[1]);
        auto lift = normalize(up) * (throttle * ornithopter.lift);

        ornithopter.position += dt * lift + dt * Vector3D(up.x, 0.0f, up.z) * ornithopter.velocity;

        // Keep the ornithopter above the terrain
        float groundY = groundDisplacement(ground.waveParamsVec,
                                           {ornithopter.position.x, ornithopter.position.z});
        ornithopter.position.y = std::max(ornithopter.position.y, groundY + 0.1f);

        ornithopter.angles.x += dt * pitch - dt * ornithopter.angles.x / (M_PI / 9);
        ornithopter.angles.y += dt * yaw;
        ornithopter.angles.z -= dt * roll + dt * ornithopter.angles.z / (M_PI / 9);
        ornithopter.rotation = Matrix4D::rotationY(ornithopter.angles.y) *
                               Matrix4D::rotationX(ornithopter.angles.x) *
                               Matrix4D::rotationZ(ornithopter.angles.z);
    }

    ornithopter.transformation = Matrix4D::translation(ornithopter.position) * ornithopter.rotation;
}
