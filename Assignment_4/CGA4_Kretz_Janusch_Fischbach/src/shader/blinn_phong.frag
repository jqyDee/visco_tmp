#version 330 core

struct Material {
    vec3 emission;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};

struct DirLight {
    vec3 direction; // direction the light travels (world space)
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

in vec3 tNormal;
in vec3 tFragPos;
out vec4 FragColor;

uniform Material uMaterial;
uniform DirLight uDirLight;
uniform vec3 uViewPos;

// see PS7-shader_glsl.pdf pages 30-44
vec3 calcDirLight(DirLight light, vec3 n, vec3 v) {
    vec3 l = normalize(-light.direction);
    vec3 h = normalize(l + v);

    float diffuse_cam_to_light = max(dot(n, l), 0.0);
    float specular_from_cam_and_shininess = diffuse_cam_to_light > 0.0 ? pow(max(dot(n, h), 0.0), uMaterial.shininess) : 0.0;

    vec3 ambient = light.ambient * uMaterial.diffuse;
    vec3 diffuse = light.diffuse * uMaterial.diffuse * diffuse_cam_to_light;
    vec3 specular = light.specular * uMaterial.specular * specular_from_cam_and_shininess;
    return ambient + diffuse + specular;
}

void main(void) {
    vec3 n = normalize(tNormal);
    vec3 v = normalize(uViewPos - tFragPos);

    vec3 color = uMaterial.emission + calcDirLight(uDirLight, n, v);
    FragColor = vec4(color, 1.0);
}
