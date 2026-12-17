#include "cube_map.h"

#include <iostream>
#include <stdexcept>

#include <stb_image/stb_image.h>

MeshCubeMap meshCubeMapCreate(const std::vector<Vector3D> &vertices,
                              const std::vector<unsigned int> &indices) {
    GLuint vao = 0, vbo = 0, ebo = 0;

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);
    {
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vector3D), vertices.data(),
                     GL_STATIC_DRAW);
        glCheckError();

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(),
                     GL_STATIC_DRAW);
        glCheckError();

        glEnableVertexAttribArray(eDataIdxCubeMap::PositionCubeMap);
        glVertexAttribPointer(eDataIdxCubeMap::PositionCubeMap, 3, GL_FLOAT, GL_FALSE,
                              sizeof(Vector3D), nullptr);
        glCheckError();
    }

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

    return MeshCubeMap{vao, vbo, ebo, (unsigned int)vertices.size(), (unsigned int)indices.size()};
}

void meshCubeMapDelete(const MeshCubeMap &mesh) {
    glDeleteBuffers(1, &mesh.vbo);
    glDeleteBuffers(1, &mesh.ebo);
    glDeleteVertexArrays(1, &mesh.vao);
}

TextureCube textureCubeLoad(const std::array<std::string, 6> &imagePaths) {
    int width = 0, height = 0, components = 0;

    // Cube maps use a left-handed convention with the origin in the top left corner, so the
    // images must not be flipped.
    stbi_set_flip_vertically_on_load(false);

    GLuint id = 0;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_CUBE_MAP, id);

    for (unsigned int i = 0; i < imagePaths.size(); i++) {
        // Load image.
        unsigned char *data = stbi_load(imagePaths[i].c_str(), &width, &height, &components, 4);
        if (data == nullptr) {
            std::cerr << "[TextureCube] couldn't load image file " << imagePaths[i] << std::endl;
            std::cerr.flush();
            glDeleteTextures(1, &id);
            throw std::runtime_error("[TextureCube] couldn't load image file " + imagePaths[i]);
        }

        // Upload data.
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA8, width, height, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, data);
        glCheckError();
        stbi_image_free(data);
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glCheckError();

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

    return TextureCube{id, (unsigned int)width, (unsigned int)height};
}

void textureCubeDelete(const TextureCube &texture) { glDeleteTextures(1, &texture.id); }

CubeMap cubeMapCreate(const std::vector<Vector3D> &vertices,
                      const std::vector<unsigned int> &indices,
                      const std::array<std::string, 6> &imagePaths) {
    MeshCubeMap mesh = meshCubeMapCreate(vertices, indices);
    TextureCube texture = textureCubeLoad(imagePaths);
    return CubeMap{mesh, texture, Matrix4D::identity()};
}

void cubeMapDelete(const CubeMap &cubeMap) {
    meshCubeMapDelete(cubeMap.mesh);
    textureCubeDelete(cubeMap.texture);
}
