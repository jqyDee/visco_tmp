#pragma once

#include "base.h"

#include <array>
#include <vector>

enum eDataIdxCubeMap { PositionCubeMap = 0 };

struct MeshCubeMap {
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;

    unsigned int size_vbo = 0;
    unsigned int size_ibo = 0;
};

// Initializes all buffer objects (VBO, IBO) and the vertex array object (VAO) of a cube map mesh.
// Each vertex only consists of a position.
//
// @param vertices Vertex positions of the mesh.
// @param indices List of indices that form triangles in the mesh.
// @return Initialized cube map mesh.
MeshCubeMap meshCubeMapCreate(const std::vector<Vector3D> &vertices,
                              const std::vector<unsigned int> &indices);

// Cleanup and delete all OpenGL buffers of a cube map mesh. Has to be called for each mesh after
// it is not used anymore.
//
// @param mesh Mesh to delete.
void meshCubeMapDelete(const MeshCubeMap &mesh);

struct TextureCube {
    GLuint id = 0;

    unsigned int width = 0;
    unsigned int height = 0;
};

// Initialize OpenGL cube map texture and load its six faces from file.
//
// @param imagePaths Paths to the six face images in the order +x, -x, +y, -y, +z, -z.
// @return Initialized cube map texture object.
TextureCube textureCubeLoad(const std::array<std::string, 6> &imagePaths);

// Delete cube map texture object. Has to be called for each texture after it is not used anymore.
//
// @param texture Cube map texture to delete.
void textureCubeDelete(const TextureCube &texture);

struct CubeMap {
    MeshCubeMap mesh;
    TextureCube texture;
    Matrix4D transformation = Matrix4D::identity();
};

// Creates a cube map (mesh + texture) that can be used to render a skybox.
//
// usage:
//  CubeMap cubeMap = cubeMapCreate(cube::vertexPos, cube::indices, imagePaths);
//  glBindVertexArray(cubeMap.mesh.vao);
//  glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap.texture.id);
//  glDrawElements(GL_TRIANGLES, cubeMap.mesh.size_ibo, GL_UNSIGNED_INT, nullptr);
//
// @param vertices Vertex positions of the cube mesh.
// @param indices List of indices that form triangles in the cube mesh.
// @param imagePaths Paths to the six face images in the order +x, -x, +y, -y, +z, -z.
// @return Initialized cube map.
CubeMap cubeMapCreate(const std::vector<Vector3D> &vertices,
                      const std::vector<unsigned int> &indices,
                      const std::array<std::string, 6> &imagePaths);

// Deletes mesh and texture of the cube map.
//
// @param cubeMap Cube map to delete.
void cubeMapDelete(const CubeMap &cubeMap);
