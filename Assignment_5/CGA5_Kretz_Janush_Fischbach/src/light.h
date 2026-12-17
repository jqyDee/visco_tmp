#pragma once

#include <mygl/base.h>

struct LightDirectional {
    Vector3D direction;

    Vector3D ambient;
    Vector3D color;
};

struct LightSpot {
    Vector3D position;
    Vector3D direction;

    Vector3D color;

    float constant;
    float linear;
    float quadratic;

    float cutoff;

    bool enabled = true;
};
