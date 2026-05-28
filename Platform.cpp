#include "Platform.h"
#include <GL/freeglut.h>

Platform::Platform(float startX, float startY, float w, float h, bool visible) {
    x = startX;
    y = startY;
    width = w;
    height = h;
    isVisible = visible;
}

void Platform::render() {
    if (!isVisible) return;

    float x1 = x - width / 2;
    float x2 = x + width / 2;
    float y1 = y - height / 2;
    float y2 = y + height / 2;

    glBegin(GL_TRIANGLES);

    glVertex2f(x1, y2);
    glVertex2f(x2, y2);
    glVertex2f(x2, y1);

    glVertex2f(x1, y2);
    glVertex2f(x2, y1);
    glVertex2f(x1, y1);

    glEnd();
}