#include "BackgroundLayer.h"
#include <GL/freeglut.h>
#include <cmath>

BackgroundLayer::BackgroundLayer() {
    scrollSpeed = 1.0f;
    y = 0.0f;
    width = 800.0f;
    height = 600.0f;
}

void BackgroundLayer::render(float cameraX, float shakeX, float shakeY) {
    if (!texture.isValid()) return;
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_TEXTURE_2D);
    texture.bind();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glColor3f(1, 1, 1);

    float offset = std::fmod((cameraX + shakeX) * scrollSpeed, width);
    float startX = -offset;
    float baseY = y + shakeY;  // <- suelo y montañas también tiemblan

    int numTiles = (width > 0.0f) ? (int)(900.0f / width) + 3 : 5;
    for (int i = -1; i < numTiles; i++) {
        float x1 = startX + i * width;
        float x2 = x1 + width;
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(x1, baseY);
        glTexCoord2f(1, 0); glVertex2f(x2, baseY);
        glTexCoord2f(1, 1); glVertex2f(x2, baseY + height);
        glTexCoord2f(0, 1); glVertex2f(x1, baseY + height);
        glEnd();
    }
    glDisable(GL_TEXTURE_2D);
}