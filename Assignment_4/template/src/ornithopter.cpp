#include "mygl/base.h"
#include "mygl/geometry.h"
#include "ornithopter.h"
#include <stdexcept>

Ornithopter ornithopterLoad(const std::string &filepath, float terrainHeightStart) {

    std::vector<Model> models = modelLoad(filepath);

    if (models.size() != Ornithopter::PART_COUNT) {
        throw std::runtime_error("[Ornithopter] number of parts do not match!");
    }
    Ornithopter ornithopter;
    ornithopter.partModel.resize(models.size());
    ornithopter.partTransformations.resize(Ornithopter::ePart::PART_COUNT, Matrix4D::identity());

    // Re-assign models to match enums (just to be safe; order should actually match the one in the
    // obj file)
    for (const auto &obj : models) {
        if (obj.name == "Ornithopter")
            ornithopter.partModel[Ornithopter::BODY] = obj;
        else if (obj.name == "wing_left_front_bottom")
            ornithopter.partModel[Ornithopter::WING_LEFT_FRONT_BOTTOM] = obj;
        else if (obj.name == "wing_left_front_top")
            ornithopter.partModel[Ornithopter::WING_LEFT_FRONT_TOP] = obj;
        else if (obj.name == "wing_left_rear_bottom")
            ornithopter.partModel[Ornithopter::WING_LEFT_REAR_BOTTOM] = obj;
        else if (obj.name == "wing_left_rear_top")
            ornithopter.partModel[Ornithopter::WING_LEFT_REAR_TOP] = obj;
        else if (obj.name == "wing_right_front_bottom")
            ornithopter.partModel[Ornithopter::WING_RIGHT_FRONT_BOTTOM] = obj;
        else if (obj.name == "wing_right_front_top")
            ornithopter.partModel[Ornithopter::WING_RIGHT_FRONT_TOP] = obj;
        else if (obj.name == "wing_right_rear_bottom")
            ornithopter.partModel[Ornithopter::WING_RIGHT_REAR_BOTTOM] = obj;
        else if (obj.name == "wing_right_rear_top")
            ornithopter.partModel[Ornithopter::WING_RIGHT_REAR_TOP] = obj;
        else if (obj.name == "headlights")
            ornithopter.partModel[Ornithopter::HEADLIGHTS] = obj;
        else if (obj.name == "strobe")
            ornithopter.partModel[Ornithopter::STROBE] = obj;
        else
            throw std::runtime_error("[Ornithopter] unkown part name: " + obj.name);
    }

    // The wings are rotated around the Y axis to the sides and then around the X
    // axis to flip them 180 degree since they are upside down
    ornithopter.wingRotationPoints[Ornithopter::ePart::WING_LEFT_FRONT_BOTTOM] = {0.6f, 1.45f,
                                                                                  0.0f};
    ornithopter.wingRotationPoints[Ornithopter::ePart::WING_LEFT_FRONT_TOP] = {0.55f, 2.4f, -0.15f};
    ornithopter.wingRotationPoints[Ornithopter::ePart::WING_LEFT_REAR_BOTTOM] = {0.5f, 1.45f,
                                                                                 -0.9f};
    ornithopter.wingRotationPoints[Ornithopter::ePart::WING_LEFT_REAR_TOP] = {0.4f, 2.4f, -1.0f};
    ornithopter.wingRotationPoints[Ornithopter::ePart::WING_RIGHT_FRONT_BOTTOM] = {-0.6f, 1.45f,
                                                                                   0.0f};
    ornithopter.wingRotationPoints[Ornithopter::ePart::WING_RIGHT_FRONT_TOP] = {-0.55f, 2.4f,
                                                                                -0.15f};
    ornithopter.wingRotationPoints[Ornithopter::ePart::WING_RIGHT_REAR_BOTTOM] = {-0.5f, 1.45f,
                                                                                  -0.9f};
    ornithopter.wingRotationPoints[Ornithopter::ePart::WING_RIGHT_REAR_TOP] = {-0.4f, 2.4f, -1.0f};

    ornithopter.positionYIdle = terrainHeightStart;
    ornithopter.positionYFlying = terrainHeightStart + 2.0f;
    ornithopter.position.y = terrainHeightStart;

    return ornithopter;
}

void ornithopterDelete(Ornithopter &ornithopter) {
    for (auto &model : ornithopter.partModel) {
        modelDelete(model);
    }

    ornithopter.partModel.clear();
    ornithopter.partTransformations.clear();
}

void animateWings(Ornithopter &ornithopter, float dt) {
    auto &wa = ornithopter.wingAnimation;

    if (wa.state == Ornithopter::eWingState::CLOSED) {
        wa.state = Ornithopter::eWingState::ROTATING_AROUND_Y;
    } else if (wa.state == Ornithopter::eWingState::ROTATING_AROUND_Y) {
        // Bring the 'parked-back' wings to the sides. This is a rotation around Y.
        float deltaAngleY = dt * wa.speedY;
        if (wa.angleY + deltaAngleY > wa.angleYOpened) {
            deltaAngleY = wa.angleYOpened - wa.angleY;
            wa.state = Ornithopter::eWingState::ROTATED_AROUND_Y;
        }
        wa.angleY += deltaAngleY;
        for (auto wing : ornithopter.ePartWings) {
            ornithopter.partTransformations[wing] =
                Matrix4D::translation(ornithopter.wingRotationPoints[wing]) *
                Matrix4D::rotationY(Ornithopter::isLeftWing(wing) ? -deltaAngleY : deltaAngleY) *
                Matrix4D::translation(-ornithopter.wingRotationPoints[wing]) *
                ornithopter.partTransformations[wing];
        }
    } else if (wa.state == Ornithopter::eWingState::ROTATED_AROUND_Y) {
        wa.state = Ornithopter::eWingState::ROTATING_AROUND_X;
    } else if (wa.state == Ornithopter::eWingState::ROTATING_AROUND_X) {
        // The wings are still upside down, rotate them 180 degree.
        // This is a rotation around X.
        float deltaAngleX = dt * wa.speedX;
        if (wa.angleX + deltaAngleX > wa.angleXOpened) {
            deltaAngleX = wa.angleXOpened - wa.angleX;
            wa.state = Ornithopter::eWingState::ROTATED_AROUND_X;
        }
        wa.angleX += deltaAngleX;
        for (auto wing : ornithopter.ePartWings) {
            ornithopter.partTransformations[wing] =
                Matrix4D::translation(ornithopter.wingRotationPoints[wing]) *
                Matrix4D::rotationX(deltaAngleX) *
                Matrix4D::translation(-ornithopter.wingRotationPoints[wing]) *
                ornithopter.partTransformations[wing];
        }
    } else if (wa.state == Ornithopter::eWingState::ROTATED_AROUND_X) {
        wa.state = Ornithopter::eWingState::FLAPPING;
        wa.t = 0.0f;
    } else if (wa.state == Ornithopter::eWingState::FLAPPING) {
        // Now we are ready to fly, the wings are in the correct position. Start
        // flapping. We start slowly and increase the flapping frequency / decrease
        // the flapping cycle time over time.
        float prevAngleZ = wa.angleZ();
        wa.t += dt;
        float deltaAngleZ = wa.angleZ() - prevAngleZ;
        for (auto wing : ornithopter.ePartWings) {
            ornithopter.partTransformations[wing] =
                Matrix4D::translation(ornithopter.wingRotationPoints[wing]) *
                Matrix4D::rotationZ(
                    ((Ornithopter::isLeftWing(wing) && Ornithopter::isTopWing(wing)) ||
                     (Ornithopter::isRightWing(wing) && Ornithopter::isBottomWing(wing)))
                        ? -deltaAngleZ
                        : deltaAngleZ) *
                Matrix4D::translation(-ornithopter.wingRotationPoints[wing]) *
                ornithopter.partTransformations[wing];
        }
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
