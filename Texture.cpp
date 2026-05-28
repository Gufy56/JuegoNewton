#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "Texture.h"

Texture::Texture() : id(0), width(0), height(0), channels(0) {}

Texture::~Texture() { release(); }

// NUEVO — mueve el handle GPU sin duplicarlo
Texture::Texture(Texture&& other) noexcept
    : id(other.id), width(other.width),
    height(other.height), channels(other.channels)
{
    other.id = 0;  // el destructor del temporal ya no borrará la textura GPU
}

// NUEVO
Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        release();             // liberar textura propia si existía
        id = other.id;
        width = other.width;
        height = other.height;
        channels = other.channels;
        other.id = 0;
    }
    return *this;
}

bool Texture::load(const std::string& filePath) {
    release();
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(filePath.c_str(),
        &width, &height, &channels, STBI_rgb_alpha);
    if (!data) return false;

    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
        width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(data);
    return true;
}

void Texture::bind()    const { glBindTexture(GL_TEXTURE_2D, id); }
void Texture::release() {
    if (id != 0) { glDeleteTextures(1, &id); id = 0; }
}