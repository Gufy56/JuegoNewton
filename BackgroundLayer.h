#pragma once
#include "Texture.h"

class BackgroundLayer {
public:

    Texture texture;

    float scrollSpeed;  

    float y;
    float width;
    float height;
    void render(float cameraX, float shakeX = 0.0f, float shakeY = 0.0f);

    BackgroundLayer();
};