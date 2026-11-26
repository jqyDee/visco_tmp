#include <cmath>
#include <stdexcept>

#include "ground.h"

float getDisplacementValue(WaveParams waveParams, Vector2D position) {
    // f(position) = amplitude * cos(omega * dot(direction, position))
    return waveParams.amplitude *
           static_cast<float>(
               cos(dot(normalize(waveParams.direction), position) * waveParams.omega));
}

float groundDisplacement(const std::vector<WaveParams> &waveParamsVec, Vector2D position) {
    float displacement = 0.0f;
    for (WaveParams waveParams : waveParamsVec) {
        displacement += getDisplacementValue(waveParams, position);
    }
    return displacement;
}

Vector3D groundNormal(const std::vector<WaveParams> &waveParamsVec, const Vector2D &pos) {
    //
    // TODO Task (1): Calculate the normal for the given position.
    //
    return Vector3D{0.0f, 1.0f, 0.0f};
}

Ground groundCreate(const std::string &filePath) {
    std::vector<Model> models = modelLoad(filePath);

    if (models.size() != 1) {
        throw std::runtime_error("[Ground] not one object!" + std::to_string(models.size()));
    }

    Ground ground;
    ground.model = models[0];

    glBindBuffer(GL_ARRAY_BUFFER, ground.model.mesh.vbo);

    GLint sizeInBytes = 0;
    glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &sizeInBytes);

    float *data = (float *)glMapBufferRange(GL_ARRAY_BUFFER, 0, sizeInBytes,
                                            GL_MAP_READ_BIT | GL_MAP_WRITE_BIT);

    if (data) {
        int numFloats = sizeInBytes / sizeof(float);

        // Displace the ground's vertices and update their normals.
        // Vertex layout: position (3 floats), normal (3 floats), uv (2 floats).
        //    position (3),        normal (3),                   uv (2)
        //   [pos.x, pos.y, pos.z, normal.x, normal.y, normal.z, uv.x, uv.y]
        for (int i = 0; i < numFloats / 8; i++) {
            float x = data[i * 8];
            float z = data[i * 8 + 2];

            float displacement = groundDisplacement(ground.waveParamsVec, {x, z});
            data[i * 8 + 1] += displacement;

            // TODO Task (1): Update the normals in the buffer.
        }

        glUnmapBuffer(GL_ARRAY_BUFFER);
    }

    return ground;
}

void groundDelete(Ground &ground) { modelDelete(ground.model); }
