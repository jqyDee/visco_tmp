#pragma once

#include "base.h"

struct Texture {
    GLuint id = 0;

    unsigned int width = 0;
    unsigned int height = 0;
};

// Initialize OpenGL texture and load it from file. The texture is always uploaded with RGBA
// channels: for images without alpha channel alpha is set to 1, for grayscale images the gray
// value is copied into the R, G and B channel.
//
// @param path Path to texture file.
// @return Initialized texture object.
Texture textureLoad(const std::string &path);

// Initialize OpenGL texture filled with a single color.
//
// @param width Texture width.
// @param height Texture height.
// @param color Color (RGB, each channel in [0, 1]) of all texels.
// @return Initialized texture object.
Texture textureCreateSingleColor(unsigned int width, unsigned int height, const Vector3D &color);

// Delete texture object. Has to be called for each texture after it is not used anymore.
//
// @param texture Texture to delete.
void textureDelete(const Texture &texture);
