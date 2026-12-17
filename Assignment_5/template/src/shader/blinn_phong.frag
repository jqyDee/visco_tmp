#version 330 core

struct Light_Directional
{
    vec3 direction;

    vec3 ambient;
    vec3 color;
};

struct Light_Spot
{
    vec3 position;
    vec3 direction;

    vec3 color;

    float constant;
    float linear;
    float quadratic;

    float cutoff;

    bool enabled;
};

// TODO Task (1): Add the texture maps of the material (see Material in src/mygl/model.h).
struct Material
{
    vec3 emission;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float shininess;
};


in vec3 tNormal;
in vec3 tFragPos;
in vec2 tUV;

out vec4 fragColor;

uniform vec3 uViewPos;
uniform Light_Directional uLightSun;
uniform Light_Spot uLightSpots[3];
uniform Material uMaterial;
uniform bool uIsGround;


vec3 brdf_blinn_phong(vec3 lightDir, vec3 viewDir, vec3 normal, vec3 diffuse, vec3 specular, float shininess)
{
    vec3 halfwayDir = normalize(lightDir + viewDir);

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);

    return (diff * diffuse) + (spec * specular);
}

// Computes the tangent space (TBN) matrix of the current fragment from the screen space
// derivatives of its position and texture coordinates. Thereby, no per vertex tangents are
// required, and mirrored texture coordinates (e.g. left and right wings) are handled correctly.
// The columns of the returned matrix are the tangent, bitangent and normal in world space.
// See: http://www.thetenthplanet.de/archives/1180
mat3 tangent_space(vec3 normal, vec3 position, vec2 uv)
{
    vec3 dp1 = dFdx(position);
    vec3 dp2 = dFdy(position);
    vec2 duv1 = dFdx(uv);
    vec2 duv2 = dFdy(uv);

    vec3 dp2perp = cross(dp2, normal);
    vec3 dp1perp = cross(normal, dp1);
    vec3 tangent = dp2perp * duv1.x + dp1perp * duv2.x;
    vec3 bitangent = dp2perp * duv1.y + dp1perp * duv2.y;

    float invmax = inversesqrt(max(dot(tangent, tangent), dot(bitangent, bitangent)));
    return mat3(tangent * invmax, bitangent * invmax, normal);
}

void main(void)
{
    vec3 normal = normalize(tNormal);
    vec3 viewDir = normalize(uViewPos - tFragPos);

    // for ground check if normal is facing the camera
    if (uIsGround && dot(normal, viewDir) < 0.0){
        normal = -normal;
    }

    // TODO Task (1): Read the normal from the normal map and transform it from tangent space to
    // world space (see tangent_space).

    // TODO Task (1): Read the material properties (ambient occlusion, diffuse, specular and
    // shininess) from the texture maps instead of using the constant material values.

    vec3 illuminance = uLightSun.ambient * uMaterial.ambient * uMaterial.diffuse + uMaterial.emission;
    illuminance += uLightSun.color * brdf_blinn_phong(-uLightSun.direction, viewDir, normal, uMaterial.diffuse, uMaterial.specular, uMaterial.shininess);

    for(int i = 0; i < 3; i++)
    {
        if(uLightSpots[i].enabled == false) continue;

        vec3 lightDir = normalize(uLightSpots[i].position - tFragPos);
        float distance = length(uLightSpots[i].position - tFragPos);
        float attenuation = 1.0 / (uLightSpots[i].constant + uLightSpots[i].linear * distance + uLightSpots[i].quadratic * (distance * distance));

        float angle = acos(dot(-lightDir, uLightSpots[i].direction));
        float intensity = (angle < uLightSpots[i].cutoff) ? 1.0 : 0.0;

        illuminance += intensity * attenuation * uLightSpots[i].color * brdf_blinn_phong(lightDir, viewDir, normal, uMaterial.diffuse, uMaterial.specular, uMaterial.shininess);
    }

    // TODO Task (3): Add the reflection of the environment (environment mapping) using the cube
    // map of the current time of day.

    // TODO Task (4): Add the emission map (self-glowing paintings), only during the night.

    fragColor = vec4(illuminance, 1.0);
}
