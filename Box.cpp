#include "Box.h"
#include "Platform.h"
#include <GL/freeglut.h>
#include <cmath>
#include <cstdlib>

static const float BOX_GRAVITY = 0.7f;
static const float BOX_MAX_VEL = 9.0f;

Box::Box(float startX, float startY, float w, float h, float mass, bool movable) {
    x = startX; y = startY;
    width = w; height = h;
    this->mass = mass;
    velocityX = 0.0f; velocityY = 0.0f;
    friction = 0.78f;
    isMovable = movable;
    isOnGround = false;
    isBeingCarried = false;
    justLanded = false;
    wasOnGround = false;
    floatTimer = (float)(rand() % 628) / 100.0f;
    floatRotation = 0.0f;
    floatRotAmp = 3.0f + (rand() % 5);
    floatRotSpeed = 0.8f + (rand() % 5) * 0.1f;
    texture.load("assets/caja.png");
}

void Box::update(std::vector<Platform>& platforms, bool gravityOn) {
    if (isBeingCarried) return;

    // ---- Friccion horizontal ----
    // En modo sin gravedad usamos casi cero friccion para que las cajas
    // vuelen horizontalmente al ser lanzadas (efecto de ingravidez)
    if (gravityOn) {
        velocityX *= friction;          // friccion normal (0.78)
    }
    else {
        velocityX *= 0.99f;             // casi sin friccion: la caja "vuela"
    }
    if (std::abs(velocityX) < 0.05f) velocityX = 0.0f;

    // ---- Sin gravedad: flotar, rotar, y MOVER horizontalmente ----
    if (!gravityOn) {
        floatTimer += 0.016f * floatRotSpeed;
        floatRotation = std::sin(floatTimer) * floatRotAmp;

        // Mover horizontalmente aunque no haya gravedad
        float nextX = x + velocityX;

        // Colisiones horizontales en modo sin gravedad
        for (auto& p : platforms) {
            float pLeft = p.x - p.width / 2, pRight = p.x + p.width / 2;
            float pTop = p.y + p.height / 2, pBottom = p.y - p.height / 2;
            float bLeft = nextX - width / 2, bRight = nextX + width / 2;
            float bBottom = y - height / 2, bTop = y + height / 2;
            if (bTop <= pBottom || bBottom >= pTop) continue;
            if (bRight > pLeft && bLeft < pRight) {
                if (velocityX > 0) nextX = pLeft - width / 2;
                else if (velocityX < 0) nextX = pRight + width / 2;
                velocityX = 0.0f;
            }
        }
        x = nextX;

        justLanded = false;
        wasOnGround = false;
        return;
    }

    // ---- Modo normal (con gravedad): resetear rotacion suavemente ----
    floatRotation *= 0.85f;

    float nextX = x + velocityX;

    // ---- Colisiones horizontales ----
    for (auto& p : platforms) {
        float pLeft = p.x - p.width / 2, pRight = p.x + p.width / 2;
        float pTop = p.y + p.height / 2, pBottom = p.y - p.height / 2;
        float bLeft = nextX - width / 2, bRight = nextX + width / 2;
        float bBottom = y - height / 2, bTop = y + height / 2;
        if (bTop <= pBottom || bBottom >= pTop) continue;
        if (bRight > pLeft && bLeft < pRight) {
            if (velocityX > 0) nextX = pLeft - width / 2;
            else if (velocityX < 0) nextX = pRight + width / 2;
            velocityX = 0;
        }
    }
    x = nextX;

    // ---- Gravedad ----
    velocityY -= BOX_GRAVITY;
    float nextY = y + velocityY;
    isOnGround = false;

    // Guardar velocidad pre-colision para justLanded
    float preCollisionVelY = velocityY;

    // ---- Colisiones verticales ----
    for (auto& p : platforms) {
        float pTop = p.y + p.height / 2, pBottom = p.y - p.height / 2;
        float pLeft = p.x - p.width / 2, pRight = p.x + p.width / 2;
        float bLeft = x - width / 2, bRight = x + width / 2;
        float bBottom = nextY - height / 2, bTop = nextY + height / 2;
        if (bRight <= pLeft || bLeft >= pRight) continue;
        if (bTop > pBottom && bBottom < pTop) {
            if (velocityY < 0) { nextY = pTop + height / 2; isOnGround = true; }
            else if (velocityY > 0) { nextY = pBottom - height / 2; }
            velocityY = 0;
        }
    }
    y = nextY;

    justLanded = (!wasOnGround && isOnGround && std::abs(preCollisionVelY) > 1.5f);
    wasOnGround = isOnGround;
}

void Box::render() {
    float x1 = x - width / 2, x2 = x + width / 2;
    float y1 = y - height / 2, y2 = y + height / 2;

    if (texture.isValid()) {
        glEnable(GL_TEXTURE_2D);
        texture.bind();
        glColor3f(1, 1, 1);
        glPushMatrix();
        glTranslatef(x, y, 0);
        glRotatef(floatRotation, 0, 0, 1);
        glTranslatef(-x, -y, 0);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(x1, y1);
        glTexCoord2f(1, 0); glVertex2f(x2, y1);
        glTexCoord2f(1, 1); glVertex2f(x2, y2);
        glTexCoord2f(0, 1); glVertex2f(x1, y2);
        glEnd();
        glPopMatrix();
        glDisable(GL_TEXTURE_2D);
    }
    else {
        glDisable(GL_TEXTURE_2D);
        glPushMatrix();
        glTranslatef(x, y, 0); glRotatef(floatRotation, 0, 0, 1); glTranslatef(-x, -y, 0);
        glColor3f(0.55f, 0.33f, 0.13f);
        glBegin(GL_QUADS);
        glVertex2f(x1, y1); glVertex2f(x2, y1);
        glVertex2f(x2, y2); glVertex2f(x1, y2);
        glEnd();
        glColor3f(0.28f, 0.15f, 0.05f);
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
        glVertex2f(x1, y1); glVertex2f(x2, y1);
        glVertex2f(x2, y2); glVertex2f(x1, y2);
        glEnd();
        glBegin(GL_LINES);
        glVertex2f(x1, y1); glVertex2f(x2, y2);
        glVertex2f(x2, y1); glVertex2f(x1, y2);
        glEnd();
        glPopMatrix();
    }
}

void Box::push(float playerVelX) {
    if (!isMovable) return;
    velocityX += playerVelX / mass;
    if (velocityX > BOX_MAX_VEL) velocityX = BOX_MAX_VEL;
    if (velocityX < -BOX_MAX_VEL) velocityX = -BOX_MAX_VEL;
}

bool Box::isTouchedHorizontally(float px, float py, float pw, float ph) const {
    float pLeft = px - pw / 2, pRight = px + pw / 2;
    float pBottom = py - ph / 2, pTop = py + ph / 2;
    float bLeft = x - width / 2, bRight = x + width / 2;
    float bBottom = y - height / 2, bTop = y + height / 2;
    if (pTop <= bBottom + 2.0f || pBottom >= bTop - 2.0f) return false;
    bool fromRight = (pRight >= bLeft - 2.0f) && (pRight <= bLeft + 8.0f);
    bool fromLeft = (pLeft <= bRight + 2.0f) && (pLeft >= bRight - 8.0f);
    return fromRight || fromLeft;
}