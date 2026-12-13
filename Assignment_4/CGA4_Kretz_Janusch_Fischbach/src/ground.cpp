#include <cmath>
#include <stdexcept>

#include "ground.h"
#include "math/vector2d.h"
#include "math/vector3d.h"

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

// We need the slope of the surface in x and in z, i.e. the partial derivatives
// H_x = dH/dx and H_z = dH/dz.
//
// Substituting the inner part of cos(...) with u = omega (d_x x + d_z z) where
// d_{{x, z}} are the components of the normalized direction of the wave and x =
// p.x and z = p.z are the position parameter. We get there by simply writing out
// the dot product of the 2 vectors p and d_i.
//
// We do this by differentiating one wave at a time:
// dW/dx = dW/du * du/dx = (-A sin(u)) * (omega d_x) = -A omega d_x sin(omega (p dot d))
// and
// dW/dz = -A omega d_z sin(omega (p dot d))
//
// Summing over the individual derivatives gives
// H_x = Sum_i -A_i omega_i d_{i,x} sin(omega_i (p dot d_i))
// and
// H_z = Sum_i -A_i omega_i d_{i,z} sin(omega_i (p dot d_i))
//
// We now have 2 vectors lying in the surface
// t_x = vec3(1, H_x, 0)
// and
// t_z = vec3(0, H_z, 1)
//
// the cross product gives us a perpendicular vector
// t_x times t_z = vec3(H_z, -1, H_z)
// which points downward (y = -1), so we negate it
// -(t_x times t_z) = vec3(-H_x, 1, -H_z)
//
// as lighting needs the unit normal, we divide by the normals length
// hat(n) = 1/(sqrt(H_x ^2 + 1 + H_z ^2)) vec3(-H_x, 1, -H_z)
Vector3D groundNormal(const std::vector<WaveParams> &waveParamsVec, const Vector2D &pos) {
    float dHdx = 0.0f, dHdz = 0.0f;
    for (const auto &w : waveParamsVec) {
        Vector2D d = normalize(w.direction);
        float s = -w.amplitude * w.omega * std::sin(w.omega * dot(d, pos));
        dHdx += s * d.x;
        dHdz += s * d.y;
    }
    return normalize(Vector3D{-dHdx, 1.0f, -dHdz});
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

            Vector3D n = groundNormal(ground.waveParamsVec, {x, z});
            data[i * 8 + 3] = n.x;
            data[i * 8 + 4] = n.y;
            data[i * 8 + 5] = n.z;
        }

        glUnmapBuffer(GL_ARRAY_BUFFER);
    }

    return ground;
}

void groundDelete(Ground &ground) { modelDelete(ground.model); }
