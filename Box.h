#pragma once
#include "Texture.h"
#include <vector>
class Platform;

class Box {
public:
    float x, y, width, height;
    float mass, velocityX, velocityY, friction;
    bool  isMovable, isOnGround, isBeingCarried;

    // ---- Sonido de aterrizaje ----
    bool  justLanded;      // true solo el frame exacto del impacto
    bool  wasOnGround;     // estado del frame anterior

    // ---- Flotación en modo sin gravedad ----
    float floatTimer;      // timer individual (distinto por caja para desincronizar)
    float floatRotation;   // ángulo visual actual en grados
    float floatRotAmp;     // amplitud: cuánto rota (-amp a +amp)
    float floatRotSpeed;   // velocidad de oscilación individual

    Texture texture;

    Box(float startX, float startY,
        float w = 60.0f, float h = 60.0f,
        float mass = 4.0f, bool movable = true);

    // gravityOn: false = modo sin gravedad (tutorial inicial)
    void update(std::vector<Platform>& platforms, bool gravityOn = true);
    void render();
    void push(float playerVelX);
    bool isTouchedHorizontally(float px, float py, float pw, float ph) const;
};