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

struct PointLight {
    vec3 position, color;
    vec3 direction; // direction of the light cone
    float angle;
    float constant, linear, quadratic;
};

in vec3 tNormal;
in vec3 tFragPos;
out vec4 FragColor;

uniform Material uMaterial;
uniform DirLight uDirLight;
uniform vec3 uViewPos;

#define NUM_POINT_LIGHTS 3
uniform bool uLightsOn;
uniform PointLight uPointLights[NUM_POINT_LIGHTS];

float angleBetween(vec3 a, vec3 b) {
    float d = dot(normalize(a), normalize(b));
    return acos(clamp(d, -1.0, 1.0));
}

vec3 calcPointLight(PointLight light, vec3 n, vec3 v, vec3 fragPos) {
    vec3 dirToLight = light.position - fragPos;

    float angleBetweenLightDirAndDirToLight = angleBetween(light.direction, -dirToLight);
    if (abs(angleBetweenLightDirAndDirToLight) > light.angle) {
        return vec3(0.0f);
    }

    float dist = length(dirToLight);
    vec3 l = dirToLight / dist; // we think this is faster than normalizing dirToLight again
    vec3 h = normalize(l + v);

    // attenuation
    // this is using a classic constant-linear-quadratic model
    float att = 1 / (light.constant + light.linear * dist + light.quadratic * pow(dist, 2));

    float diffuse_cam_to_light = max(dot(n, l), 0.0);
    float specular_from_cam_and_shininess = diffuse_cam_to_light > 0.0 ? pow(max(dot(n, h), 0.0), uMaterial.shininess) : 0.0;

    // no ambient, as this is only a point light (sun, and moon provide it)
    vec3 diffuse = light.color * uMaterial.diffuse * diffuse_cam_to_light;
    vec3 specular = light.color * uMaterial.specular * specular_from_cam_and_shininess;
    return att * (diffuse + specular);
}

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
    if (uLightsOn) {
        for (int i = 0; i < NUM_POINT_LIGHTS; i++) {
            color += calcPointLight(uPointLights[i], n, v, tFragPos);
        }
    }

    FragColor = vec4(color, 1.0);
}
