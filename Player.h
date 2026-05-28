#pragma once
#include <vector>
#include <string>
#include "Texture.h"

class Platform;

enum PlayerState { IDLE, RUN, JUMP, FALL, PUSH, CARRY };

class Player {
public:
    float x, y, width, height;
    float velocityX, velocityY, accelerationX;
    float maxSpeed, friction, walkSpeed, sprintSpeed;
    bool  isSprinting, isOnGround, facingRight, isPushing;
    float gravity, jumpForce;
    float coyoteTimer, jumpBuffer;
    float noGravitySpaceTimer;

    PlayerState currentState;

    enum HeadState {
        HEAD_IDLE, HEAD_BLUSH, HEAD_SWEAT,
        HEAD_EFFORT, HEAD_EFFORT_BLUSH, HEAD_SURPRISED
    };
    HeadState currentHeadState;

    // ---- Texturas cuerpo ----
    Texture idleTexture;
    Texture runTexture1, runTexture2, runTexture3;
    Texture jumpTexture, pushingTexture;

    // ---- Texturas carry ----
    // TAMAÑO DEL SPRITE DE CARRY:
    //   Si el PNG es más grande o tiene proporciones distintas a idle.png,
    //   ajusta CARRY_W y CARRY_H hasta que se vea bien en pantalla.
    //   Los demás sprites del cuerpo usan width=50 x height=50 unidades.
    static constexpr float CARRY_W = 70.0f;  // ← cambia este valor
    static constexpr float CARRY_H = 70.0f;  // ← cambia este valor
    Texture carryIdleTexture;
    Texture carryRun1Texture, carryRun2Texture, carryRun3Texture;

    // ---- Texturas cabeza ----
    Texture headIdleTexture, headBlushTexture, headSweatTexture;
    Texture headEffortTexture, headEffortBlushTexture, headSurprisedTexture;

    // ---- Animación ----
    float animationTimer;
    int   currentRunFrame;
    int   runAnimationSequence[4];
    float jumpTimer;
    bool  jumpStarted;
    float headOffsetX, headOffsetY;
    float collisionTopOffset;
    float headRotation, idleTimer;
    float bodyOffsetY, bodyRotation;

    // ---- Sistema carry ----
    bool      isCarrying;
    bool      pickupEffectActive;   // cara cambia 1s al recoger
    float     pickupEffectTimer;
    HeadState pickupEffectTarget;   // cara durante el efecto
    HeadState pickupBaseHead;       // cara base mientras carga

    // ---- Override externo de cara (fatiga) ----
    bool fatigueOverride;  // cuando true, Game controla currentHeadState

    Player(float startX, float startY);
    void loadTextures();
    void update(std::vector<Platform>& platforms);
    void render();

    void moveLeft();
    void moveRight();
    void stop();
    void jump();
    void startSprint();
    void stopSprint();

    bool checkCollision(float px, float py, float pw, float ph);
};