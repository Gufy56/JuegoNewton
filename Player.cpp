#include "Player.h"
#include "Platform.h"
#include <GL/freeglut.h>
#include <cmath>

Player::Player(float startX, float startY) {
    x = startX; y = startY;
    width = 50.0f; height = 50.0f;
    velocityX = 0; velocityY = 0; accelerationX = 0;
    walkSpeed = 7.0f; sprintSpeed = 11.0f; maxSpeed = walkSpeed;
    isSprinting = false; friction = 0.85f;
    gravity = 0.7f; jumpForce = 13.0f;
    isOnGround = false; facingRight = true; isPushing = false;
    coyoteTimer = 0; jumpBuffer = 0;
    currentState = IDLE; currentHeadState = HEAD_IDLE;
    animationTimer = 0; currentRunFrame = 0;
    runAnimationSequence[0] = 0; runAnimationSequence[1] = 1;
    runAnimationSequence[2] = 2; runAnimationSequence[3] = 1;
    jumpTimer = 0; jumpStarted = false;
    headOffsetX = 0; headOffsetY = 45.0f; headRotation = 0;
    idleTimer = 0; bodyOffsetY = 0; bodyRotation = 0;
    collisionTopOffset = headOffsetY + 35.0f;
    noGravitySpaceTimer = 0.0f;

    isCarrying = false;
    pickupEffectActive = false;
    pickupEffectTimer = 0.0f;
    pickupEffectTarget = HEAD_IDLE;
    pickupBaseHead = HEAD_IDLE;
    fatigueOverride = false;

    loadTextures();
}

void Player::loadTextures() {
    idleTexture.load("assets/idle.png");
    runTexture1.load("assets/run1.png");
    runTexture2.load("assets/run2.png");
    runTexture3.load("assets/run3.png");
    jumpTexture.load("assets/jump.png");
    pushingTexture.load("assets/pushing.png");
    carryIdleTexture.load("assets/carry_idle.png");
    carryRun1Texture.load("assets/carry_run1.png");
    carryRun2Texture.load("assets/carry_run2.png");
    carryRun3Texture.load("assets/carry_run3.png");
    headIdleTexture.load("assets/head_idle.png");
    headBlushTexture.load("assets/head_blush.png");
    headSweatTexture.load("assets/head_sweat.png");
    headEffortTexture.load("assets/head_effort.png");
    headEffortBlushTexture.load("assets/head_effort_blush.png");
    headSurprisedTexture.load("assets/head_surprised.png");
}

void Player::update(std::vector<Platform>& platforms) {

    isPushing = false;

    float baseAccel = isSprinting ? 1.4f : 0.5f;
    if (accelerationX > 0) accelerationX = baseAccel;
    else if (accelerationX < 0) accelerationX = -baseAccel;

    velocityX += accelerationX;
    if (velocityX > maxSpeed) velocityX = maxSpeed;
    if (velocityX < -maxSpeed) velocityX = -maxSpeed;
    velocityX *= friction;

    float nextX = x + velocityX;

    if (jumpStarted) { jumpTimer += 0.1f; if (jumpTimer >= 0.7f) jumpStarted = false; }

    // ---- Colisiones horizontales con plataformas ----
    for (auto& p : platforms) {
        float pLeft = p.x - p.width / 2, pRight = p.x + p.width / 2;
        float pTop = p.y + p.height / 2, pBottom = p.y - p.height / 2;
        float pl = nextX - width / 2, pr = nextX + width / 2;
        float pb = y - height / 2, pt = y + collisionTopOffset;
        if (pt <= pBottom || pb >= pTop) continue;
        if (pr > pLeft && pl < pRight) {
            if (velocityX > 0) nextX = pLeft - width / 2;
            else if (velocityX < 0) nextX = pRight + width / 2;
            velocityX = 0;
            if (accelerationX != 0 && isOnGround) isPushing = true;
        }
    }
    x = nextX;

    velocityY -= gravity;
    float nextY = y + velocityY;
    isOnGround = false;

    // ---- Colisiones verticales con plataformas ----
    for (auto& p : platforms) {
        float pTop = p.y + p.height / 2, pBottom = p.y - p.height / 2;
        float pLeft = p.x - p.width / 2, pRight = p.x + p.width / 2;
        float pl = x - width / 2, pr = x + width / 2;
        float pb = nextY - height / 2, pt = nextY + collisionTopOffset;
        if (pr <= pLeft || pl >= pRight) continue;
        if (pt > pBottom && pb < pTop) {
            if (velocityY < 0) { nextY = pTop + height / 2; isOnGround = true; }
            else if (velocityY > 0) { nextY = pBottom - collisionTopOffset; }
            velocityY = 0;
        }
    }
    y = nextY;

    // ---- Coyote time ----
    if (isOnGround) coyoteTimer = 0.15f;
    else { coyoteTimer -= 0.016f; if (coyoteTimer < 0) coyoteTimer = 0; }

    // ---- Jump buffer ----
    if (jumpBuffer > 0) { jumpBuffer -= 0.016f; if (jumpBuffer < 0) jumpBuffer = 0; }
    if (jumpBuffer > 0 && coyoteTimer > 0) {
        velocityY = jumpForce; jumpBuffer = 0; coyoteTimer = 0;
        jumpStarted = true; jumpTimer = 0; isOnGround = false;
    }

    // ---- Estado ----
    if (!isOnGround && !isCarrying) {
        currentState = (velocityY > 0) ? JUMP : FALL;
    }
    else if (isCarrying) {
        currentState = CARRY;
    }
    else if (isPushing) {
        currentState = PUSH;
    }
    else if (std::abs(velocityX) > 0.2f) {
        currentState = RUN;
    }
    else {
        currentState = IDLE;
    }

    // ---- Animación de movimiento (RUN y CARRY) ----
    if (currentState == RUN || currentState == CARRY) {
        animationTimer += std::abs(velocityX) * 0.015f;
        if (animationTimer >= 1.0f) {
            if (++currentRunFrame > 3) currentRunFrame = 0;
            animationTimer = 0;
        }
    }

    // ---- Estado de la cabeza ----
// FIX: durante fatiga usa bob idle (evita cabeza flotando o congelada)
    if (noGravitySpaceTimer > 0.0f) {
        noGravitySpaceTimer -= 0.016f;
        if (noGravitySpaceTimer < 0.0f) noGravitySpaceTimer = 0.0f;
        if (!fatigueOverride && !isCarrying)
            currentHeadState = HEAD_SURPRISED;
    }
    else if (!fatigueOverride) {
        if (pickupEffectActive) {
            pickupEffectTimer -= 0.016f;
            if (pickupEffectTimer <= 0.0f) {
                pickupEffectActive = false;
                currentHeadState = isCarrying ? pickupBaseHead : HEAD_IDLE;
            }
            else {
                currentHeadState = pickupEffectTarget;
            }
        }
        else if (isCarrying) {
            currentHeadState = pickupBaseHead;
        }
        else if (!isOnGround) {
            currentHeadState = HEAD_SURPRISED;
        }
        else if (std::abs(velocityX) > 5.0f) {
            // Sprint rápido → esfuerzo
            currentHeadState = HEAD_EFFORT;
        }
        else {
            // Estado normal: SIEMPRE vuelve a idle cuando no hay condición especial
            // (isPushing ya no se chequea aquí; resolvePlayerBoxCollisions lo maneja)
            currentHeadState = HEAD_IDLE;
        }
    }

    // ---- Posición cabeza / cuerpo ----
    if (currentState == IDLE) {
        idleTimer += 0.05f;
        headOffsetY = 45.0f + std::sin(idleTimer) * 2.5f;
        bodyOffsetY = std::sin(idleTimer) * 1.0f;
    }
    else if (currentState == PUSH) {
        idleTimer = 0; headOffsetY = 38.0f; bodyOffsetY = 0;
    }
    else if (currentState == CARRY) {
        idleTimer = 0;
        headOffsetY = 36.0f;  // ← cabeza más baja cuando carga, ajusta aquí
        bodyOffsetY = 0;
    }
    else {
        idleTimer = 0; headOffsetY = 45.0f; bodyOffsetY = 0;
    }
    collisionTopOffset = headOffsetY + 35.0f;

    // ---- Inclinación cuerpo ----
    if (currentState == RUN || currentState == PUSH || currentState == CARRY) {
        bodyRotation = velocityX * 1.5f;
        headRotation = velocityX * 0.4f;
    }
    else {
        bodyRotation *= 0.8f;
        headRotation *= 0.8f;
    }
}

void Player::render() {
    float u1 = facingRight ? 0.0f : 1.0f;
    float u2 = facingRight ? 1.0f : 0.0f;

        if (currentState == CARRY) {
            Texture* carryTex = &carryIdleTexture;
            if (std::abs(velocityX) > 0.2f) {
                switch (runAnimationSequence[currentRunFrame]) {
                case 0: carryTex = &carryRun1Texture; break;
                case 1: carryTex = &carryRun2Texture; break;
                case 2: carryTex = &carryRun3Texture; break;
                }
            }

            // Alinear pies del sprite carry con los pies del cuerpo normal.
            // Si CARRY_H > height el sprite queda más bajo; este offset lo sube.
            float feetAlign = (CARRY_H - height) / 2.0f;

            float cx1 = x - CARRY_W / 2, cx2 = x + CARRY_W / 2;
            float cy1 = (y - CARRY_H / 2) + bodyOffsetY + feetAlign;
            float cy2 = (y + CARRY_H / 2) + bodyOffsetY + feetAlign;

            glEnable(GL_TEXTURE_2D); carryTex->bind(); glColor3f(1, 1, 1);
            glPushMatrix();
            glTranslatef(x, y, 0); glRotatef(-bodyRotation, 0, 0, 1); glTranslatef(-x, -y, 0);
            glBegin(GL_QUADS);
            glTexCoord2f(u1, 0); glVertex2f(cx1, cy1);
            glTexCoord2f(u2, 0); glVertex2f(cx2, cy1);
            glTexCoord2f(u2, 1); glVertex2f(cx2, cy2);
            glTexCoord2f(u1, 1); glVertex2f(cx1, cy2);
            glEnd();
            glPopMatrix(); glDisable(GL_TEXTURE_2D);
        }
        else {
        // ---- Cuerpo normal ----
        Texture* bodyTex = &idleTexture;
        switch (currentState) {
        case IDLE: bodyTex = &idleTexture; break;
        case PUSH: bodyTex = &pushingTexture; break;
        case RUN:
            switch (runAnimationSequence[currentRunFrame]) {
            case 0: bodyTex = &runTexture1; break;
            case 1: bodyTex = &runTexture2; break;
            case 2: bodyTex = &runTexture3; break;
            }
            break;
        case JUMP: case FALL:
            bodyTex = jumpStarted ? &jumpTexture : &runTexture3; break;
        default: break;
        }

        float x1 = x - width / 2, x2 = x + width / 2;
        float y1 = (y - height / 2) + bodyOffsetY, y2 = (y + height / 2) + bodyOffsetY;

        glEnable(GL_TEXTURE_2D); bodyTex->bind(); glColor3f(1, 1, 1);
        glPushMatrix();
        glTranslatef(x, y, 0); glRotatef(-bodyRotation, 0, 0, 1); glTranslatef(-x, -y, 0);
        glBegin(GL_QUADS);
        glTexCoord2f(u1, 0); glVertex2f(x1, y1);
        glTexCoord2f(u2, 0); glVertex2f(x2, y1);
        glTexCoord2f(u2, 1); glVertex2f(x2, y2);
        glTexCoord2f(u1, 1); glVertex2f(x1, y2);
        glEnd();
        glPopMatrix(); glDisable(GL_TEXTURE_2D);
    }

    // ---- Cabeza ----
    Texture* headTex = &headIdleTexture;
    switch (currentHeadState) {
    case HEAD_IDLE:         headTex = &headIdleTexture;        break;
    case HEAD_BLUSH:        headTex = &headBlushTexture;       break;
    case HEAD_SWEAT:        headTex = &headSweatTexture;       break;
    case HEAD_EFFORT:       headTex = &headEffortTexture;      break;
    case HEAD_EFFORT_BLUSH: headTex = &headEffortBlushTexture; break;
    case HEAD_SURPRISED:    headTex = &headSurprisedTexture;   break;
    }

    float hw = 70.0f, hh = 70.0f;
    float hx = x + headOffsetX, hy = y + headOffsetY;

    glEnable(GL_TEXTURE_2D); headTex->bind();
    glPushMatrix();
    glTranslatef(hx, hy, 0); glRotatef(headRotation, 0, 0, 1); glTranslatef(-hx, -hy, 0);
    glBegin(GL_QUADS);
    glTexCoord2f(u1, 0); glVertex2f(hx - hw / 2, hy - hh / 2);
    glTexCoord2f(u2, 0); glVertex2f(hx + hw / 2, hy - hh / 2);
    glTexCoord2f(u2, 1); glVertex2f(hx + hw / 2, hy + hh / 2);
    glTexCoord2f(u1, 1); glVertex2f(hx - hw / 2, hy + hh / 2);
    glEnd();
    glPopMatrix(); glDisable(GL_TEXTURE_2D);
}

void Player::moveLeft() { accelerationX = -0.5f; facingRight = false; }
void Player::moveRight() { accelerationX = 0.5f; facingRight = true; }
void Player::stop() { accelerationX = 0.0f; }
void Player::jump() {
    if (isCarrying) return;   // no saltar mientras carga
    jumpBuffer = 0.15f;
}
void Player::startSprint() { isSprinting = true;  maxSpeed = sprintSpeed; }
void Player::stopSprint() { isSprinting = false; maxSpeed = walkSpeed; }
bool Player::checkCollision(float px, float py, float pw, float ph) {
    float la = x - width / 2, ra = x + width / 2, ta = y + collisionTopOffset, ba = y - height / 2;
    float lb = px - pw / 2, rb = px + pw / 2, tb = py + ph / 2, bb = py - ph / 2;
    if (ra<lb || la>rb) return false;
    if (ta<bb || ba>tb) return false;
    return true;
}