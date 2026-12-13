#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;

// Number of Gaussian bumps forming the sandworm (must match assignment_4.cpp).
#define WORM_POINTS 30

uniform bool uIsGround;
uniform vec3 uWormPoint[WORM_POINTS]; // xz = position on the path, y = amplitude A
uniform float uWormWidth[WORM_POINTS]; // Gaussian width sigma

out vec3 tNormal;
out vec3 tFragPos;

void main(void) {
    vec3 pos = aPosition;
    vec3 normal = aNormal;

    // worm: raise the ground by a sum of Gaussian bumps
    //   b(p) = sum_i A_i * exp(-|p - c_i|^2 / sigma_i^2)
    // Neighbouring bumps blend into one smooth body; the surface has no edges or creases.
    if (uIsGround) {
        vec2 p = pos.xz;
        float b = 0.0;          // total bump height
        vec2 gradB = vec2(0.0); // its gradient (d/dx, d/dz)

        for (int i = 0; i < WORM_POINTS; i++) {
            vec2 diff = p - uWormPoint[i].xz;
            float dist2 = dot(diff, diff);
            float sigma2 = uWormWidth[i] * uWormWidth[i];

            // beyond 3 sigma the contribution is < 0.02 % -> skip
            if (dist2 < 9.0 * sigma2) {
                float g = uWormPoint[i].y * exp(-dist2 / sigma2);
                b += g;
                // d/dp of A exp(-|p-c|^2 / s^2) = -2 (p - c) / s^2 * A exp(...)
                gradB += -2.0 / sigma2 * g * diff;
            }
        }

        if (b > 0.0) {
            // ground slope recovered from the wave normal n = normalize(-Hx, 1, -Hz)
            float Hx = -normal.x / normal.y;
            float Hz = -normal.z / normal.y;

            // new surface y = H + b  ->  n = normalize(-dy/dx, 1, -dy/dz)
            pos.y += b;
            normal = normalize(vec3(-(Hx + gradB.x), 1.0, -(Hz + gradB.y)));
        }
    }

    gl_Position = uProj * uView * uModel * vec4(pos, 1.0);
    tFragPos = vec3(uModel * vec4(pos, 1.0));
    tNormal = normalize(mat3(transpose(inverse(uModel))) * normal);
}
