#pragma once

class Platform {
public:
    float x, y;
    float width, height;
    bool isVisible;

    Platform(float startX, float startY, float w, float h, bool visible = true);

    void render();
};