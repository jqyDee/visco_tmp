#pragma once

#include "mesh.h"
#include "texture.h"

struct Material {
    std::string name;

    Vector3D emission;
    Vector3D ambient;
    Vector3D diffuse;
    Vector3D specular;
    float shininess;

    // Texture maps of the material. All texels are in the range [0, 1] and have RGBA channels.
    // If a map is not given in the .mtl file, a 1x1 texture is created from the constant
    // material values (see materialLoad), so every material has all maps.
    Texture map_ambient;   // ambient occlusion (map_Ka)
    Texture map_diffuse;   // diffuse color (map_Kd)
    Texture map_specular;  // specular color (map_Ks)
    Texture map_shininess; // shininess divided by 1000 (map_Ns)
    Texture map_normal;    // tangent space normals (map_Bump)
    Texture map_emission;  // emission color (map_Ke), black if not given; it is added on top of
                           // the constant emission, which the headlights and the strobe use

    unsigned int indexOffset;
    unsigned int indexCount;
};

void materialDelete(std::vector<Material> &materials);
void materialDelete(Material &material);

struct Model {
    Mesh mesh;
    std::string name;
    std::vector<Material> material;
};

std::vector<Model> modelLoad(const std::string &filepath);
void modelDelete(std::vector<Model> &models);
void modelDelete(Model &model);
