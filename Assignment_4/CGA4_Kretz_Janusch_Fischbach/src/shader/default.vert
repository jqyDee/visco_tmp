#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProj;

uniform bool uIsGround;
uniform vec3 uSphereCenter;
uniform float uSphereRadius;

out vec3 tNormal;
out vec3 tFragPos;

void main(void) {
    vec3 pos = aPosition;
    vec3 normal = aNormal;

    // worm
    if (uIsGround) {
        vec2 diff = pos.xz - uSphereCenter.xz;
        float dist2 = dot(diff, diff);
        float r2 = uSphereRadius * uSphereRadius;
        if (dist2 < r2) {
            float ySphere = uSphereCenter.y + sqrt(r2 - dist2);
            if (ySphere > pos.y) {
                pos.y = ySphere;
                normal = normalize(pos - uSphereCenter);
            }
        }
    }

    gl_Position = uProj * uView * uModel * vec4(pos, 1.0);
    tFragPos = vec3(uModel * vec4(pos, 1.0));
    tNormal = normalize(mat3(transpose(inverse(uModel))) * normal);
}
