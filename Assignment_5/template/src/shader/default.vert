#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;
uniform float uTimeWorld;
uniform bool uIsGround;

out vec3 tNormal;
out vec3 tFragPos;
out vec2 tUV;

#define PI 3.14159265359
#define TWO_PI 6.28318530718


// If the ground is rendered, we need to animate the sand worm.
// The sand worm moves on a circle around the center (ignoring the y component).
// Additionally, the circle is overlaid with a sine curve, so the path is wavy instead of perfectly round.
const float WORM_PATH_RADIUS = 35.0; // base radius of the worm's path
const float WORM_LENGTH_ANGLE = PI / 2.0; // length of the worm, as an angle in radians along the path
const float WORM_ROUND_DURATION = 10.0; // seconds the worm takes for a whole round
const float WORM_HALF_WIDTH = 6.0; // distance from the path's center line to the edge of the bump
const float WORM_MAX_HEIGHT = 3.0; // how high the worm lifts the ground at its highest point
const float PATH_WAVE_AMPLITUDE = 10.0; // how far the path swings in and out from the base radius (sine amplitude)
const float PATH_WAVE_COUNT = round(3.0); // number of waves per round (keep it a whole number)

// How much the worm lifts the ground at a world position (given as xz).
float groundLiftByWorm(vec2 posXZ)
{
    // Angle of this point around the center.
    float pointAngle = atan(posXZ.y, posXZ.x);

    // Radius of the wavy path at this angle.
    float pathRadiusHere = WORM_PATH_RADIUS + PATH_WAVE_AMPLITUDE * sin(PATH_WAVE_COUNT * pointAngle);

    // Across the body: 1 on the path's center line, 0 at the edge of the worm.
    float distanceToPath = abs(length(posXZ) - pathRadiusHere);
    float acrossBody = 1.0 - clamp(distanceToPath / WORM_HALF_WIDTH, 0.0, 1.0);
    if (acrossBody <= 0.0) return 0.0; // too far from the path

    // Angle where the worm's head currently is.
    float headAngle = TWO_PI * mod(uTimeWorld, WORM_ROUND_DURATION) / WORM_ROUND_DURATION;

    // How far this point is behind the head, as an angle in [0, 2π).
    float angleBehindHead = mod(headAngle - pointAngle, TWO_PI);
    if (angleBehindHead > WORM_LENGTH_ANGLE) return 0.0; // not on the worm's body

    // Along the body: 0 at the head, 1 in the middle, 0 at the tail.
    float alongBody = sin(PI * angleBehindHead / WORM_LENGTH_ANGLE);

    return WORM_MAX_HEIGHT * alongBody * smoothstep(0.0, 1.0, acrossBody);
}

void main(void)
{
    vec4 worldPos = uModel * vec4(aPosition, 1.0);
    vec3 worldNormal = normalize(mat3(transpose(inverse(uModel))) * aNormal);

    if (uIsGround) {
        // Lift the ground where the worm is.
        worldPos.y += groundLiftByWorm(worldPos.xz);

        // Tilt the normal along the slope of the lifted ground, so the lighting follows the bump.
        // The slope is estimated by sampling the lift a small step to each side.
        const float sampleStep = 0.1;
        float slopeX = (groundLiftByWorm(worldPos.xz + vec2(sampleStep, 0.0)) - groundLiftByWorm(worldPos.xz - vec2(sampleStep, 0.0))) / (2.0 * sampleStep);
        float slopeZ = (groundLiftByWorm(worldPos.xz + vec2(0.0, sampleStep)) - groundLiftByWorm(worldPos.xz - vec2(0.0, sampleStep))) / (2.0 * sampleStep);
        worldNormal = normalize(worldNormal + vec3(-slopeX, 0.0, -slopeZ));
    }

    gl_Position = uProj * uView * worldPos;
    tFragPos = worldPos.xyz;
    tNormal = worldNormal;
    tUV = aUV;
}
