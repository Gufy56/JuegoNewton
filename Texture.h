#pragma once
#include <string>
#include <GL/freeglut.h>

class Texture {
public:
    Texture();
    ~Texture();

    // Copiar duplicaría el handle de GPU y causaría double-free -> eliminado
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    // Mover transfiere el handle sin duplicarlo
    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;

    bool load(const std::string& filePath);
    void bind() const;
    void release();
    bool isValid() const { return id != 0; }

private:
    GLuint id;
    int width, height, channels;
};