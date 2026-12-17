#version 330 core

in vec3 tNormal;
in vec3 tFragPos;
out vec4 FragColor;

uniform vec3 uViewPos;
uniform bool uIsGround;

void main(void) {
    vec3 normal = normalize(tNormal);

    if (uIsGround && dot(normal, normalize(uViewPos - tFragPos)) < 0.0) {
        normal = -normal;
    }

    FragColor = vec4((normal + vec3(1.0, 1.0, 1.0)) * 0.5, 1.0);
}
