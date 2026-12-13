#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;

#define NUM_SPHERES 30

uniform bool uIsGround;
uniform vec3 uSphereCenter[NUM_SPHERES];
uniform float uSphereRadius[NUM_SPHERES];

out vec3 tNormal;
out vec3 tFragPos;

void main(void) {
    vec3 pos = aPosition;
    vec3 normal = aNormal;

    // worm
    if (uIsGround) {
        for(int i = 0; i < NUM_SPHERES; i++) {
            vec2 diff = pos.xz - uSphereCenter[i].xz;
            // we use the squared distance to reduce the calculation of square roots
            float dist2 = dot(diff, diff);
            float r2 = uSphereRadius[i] * uSphereRadius[i];

            // check if position is inside of the sphere, if so update the height of
            // the ground according to the spheres dimensionsV
            if (dist2 < r2) {
                // displacement in the y dir
                float ySphere = uSphereCenter[i].y + sqrt(r2 - dist2);
                if (ySphere > pos.y) {
                    pos.y = ySphere;
                    // recalculate the normal for the displaces ground
                    // for a sphere this is simply the direction from the spheres
                    // center to the displaced position, normalized
                    normal = normalize(pos - uSphereCenter[i]);
                }
            }
        }
    }

    gl_Position = uProj * uView * uModel * vec4(pos, 1.0);
    tFragPos = vec3(uModel * vec4(pos, 1.0));
    tNormal = normalize(mat3(transpose(inverse(uModel))) * normal);
}
