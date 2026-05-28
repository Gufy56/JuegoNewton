#include "HouseScreen.h"
#include "AudioManager.h"
#include <GL/freeglut.h>
#include "Game.h"
#include <cmath>

// ============================================================
//  Definicion de estaticos
// ============================================================
bool HouseScreen::law1Unlocked = true;
bool HouseScreen::law2Unlocked = false;
bool HouseScreen::law3Unlocked = false;

float HouseScreen::newtonX = 340.0f;
float HouseScreen::newtonVelX = 0.0f;
float HouseScreen::promptTimer = 0.0f;
float HouseScreen::frameTimer = 0.0f;
int   HouseScreen::currentFrame = 0;

const float HouseScreen::FRAME_TIME = 0.3f;   // segundos por fotograma
const float HouseScreen::MOVE_SPEED = 4.0f;
const float HouseScreen::FRICTION = 0.80f;

Texture HouseScreen::frames[3][6];
Texture HouseScreen::enterButtonTex;
Texture HouseScreen::bubbleTex;
Texture HouseScreen::lockedTex;

// Posiciones de puerta ajustadas segun el concepto SVG
// cx = centro X de la puerta en coordenadas de pantalla (0-800)
HouseScreen::Door HouseScreen::doors[3] = {
    { 240.0f, 60.0f, SCENE_ZONE1, true  },   // LEY I
    { 400.0f, 60.0f, SCENE_ZONE2, false },   // LEY II
    { 580.0f, 60.0f, SCENE_ZONE3, false },   // LEY III
};

// ============================================================
//  init y LoadTextures  (llamado cada vez que Newton entra a la casa)
// ============================================================
void HouseScreen::loadTextures() {
    const char* prefix[3] = {
        "assets/interior_casa_puerta1_",
        "assets/interior_casa_puerta2_",
        "assets/interior_casa_puerta3_"
    };
    char path[128];
    for (int set = 0; set < 3; set++) {
        for (int f = 0; f < 6; f++) {
            snprintf(path, sizeof(path), "%s%d.png", prefix[set], f + 1);
            frames[set][f].load(path);
        }
    }
    enterButtonTex.load("assets/entrar_e.png");
    // bloqueado.png opcional:
    bubbleTex.load("assets/prompt_bubble.png");  // sprite tipo nube/cartel
    lockedTex.load("assets/locked.png");         // sprite de candado/bloqueado
}

void HouseScreen::init() {
    // Solo resetear estado — texturas ya cargadas desde loadTextures()
    doors[0].unlocked = law1Unlocked;
    doors[1].unlocked = law2Unlocked;
    doors[2].unlocked = law3Unlocked;

    newtonX = 340.0f;
    newtonVelX = 0.0f;
    promptTimer = 0.0f;
    frameTimer = 0.0f;
    currentFrame = 0;

    AudioManager::startChimenea();
}

// ============================================================
//  Movimiento
// ============================================================
void HouseScreen::moveLeft() { newtonVelX = -MOVE_SPEED; }
void HouseScreen::moveRight() { newtonVelX = MOVE_SPEED; }
void HouseScreen::stopMoving() { newtonVelX = 0.0f; }

// ============================================================
//  update
// ============================================================
void HouseScreen::update(float dt) {
    promptTimer += dt * 4.0f;

    // Animacion del fondo
    frameTimer += dt;
    if (frameTimer >= FRAME_TIME) {
        frameTimer = 0.0f;
        currentFrame = (currentFrame + 1) % 6;
    }

    // Movimiento de Newton (Game ya lo maneja, este solo registra el timer)
}

// ============================================================
//  Helpers de proximidad
// ============================================================
int HouseScreen::activeDoorSet() {
    if (law3Unlocked) return 2;
    if (law2Unlocked) return 1;
    return 0;
}

int HouseScreen::nearestDoor() {
    for (int i = 0; i < 3; i++) {
        if (std::abs(newtonX - doors[i].cx) < doors[i].range)
            return i;
    }
    return -1;
}

int HouseScreen::nearestUnlockedDoor() {
    int d = nearestDoor();
    if (d >= 0 && doors[d].unlocked) return d;
    return -1;
}

bool HouseScreen::nearExit() {
    return std::abs(newtonX - 428.0f) < 70.0f;   // centrado en el boton Salir
}

// ============================================================
//  onInteract  (tecla E)
// ============================================================
void HouseScreen::onInteract() {
    // 1. Puerta desbloqueada cercana -> entrar al nivel
    int d = nearestUnlockedDoor();
    if (d >= 0) {
        AudioManager::playPuerta();
        AudioManager::stopChimenea();
        AudioManager::stopPasosMadera();
        SceneManager::setScene(doors[d].target);
        return;
    }

    // 2. Puerta BLOQUEADA cercana -> no hacer nada (candado)
    int anyNear = nearestDoor();
    if (anyNear >= 0) return;   // bloqueada: bloquea la accion de salir

    // 3. Cualquier otro lugar -> salir de la casa
    AudioManager::playPuerta();
    AudioManager::stopChimenea();
    AudioManager::stopPasosMadera();
    SceneManager::setScene(SCENE_TUTORIAL);
}

// ============================================================
//  renderPrompt  (pulso [E])
// ============================================================
void HouseScreen::renderPrompt(float x, float y) {
    float alpha = 0.72f + 0.28f * std::sin(promptTimer);
    glColor4f(1.0f, 0.88f, 0.2f, alpha);
    glRasterPos2f(x - 14.0f, y);
    const char* msg = "[ E ]";
    for (const char* c = msg; *c; ++c)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
}

// ============================================================
//  renderFallback  (sin sprites — quads de color)
// ============================================================
void HouseScreen::renderFallback() {
    glDisable(GL_TEXTURE_2D);
    // Pared
    glColor3f(0.47f, 0.42f, 0.34f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(800, 0);
    glVertex2f(800, 600); glVertex2f(0, 600);
    glEnd();
    // Suelo
    glColor3f(0.29f, 0.21f, 0.13f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(800, 0);
    glVertex2f(800, 130); glVertex2f(0, 130);
    glEnd();
    // Puerta 1 (verde)
    glColor3f(0.13f, 0.45f, 0.19f);
    glBegin(GL_QUADS);
    glVertex2f(168, 130); glVertex2f(228, 130);
    glVertex2f(228, 310); glVertex2f(168, 310);
    glEnd();
    // Puertas 2 y 3 (gris)
    glColor3f(0.34f, 0.30f, 0.28f);
    glBegin(GL_QUADS);
    glVertex2f(302, 130); glVertex2f(362, 130);
    glVertex2f(362, 310); glVertex2f(302, 310);
    glVertex2f(436, 130); glVertex2f(496, 130);
    glVertex2f(496, 310); glVertex2f(436, 310);
    glEnd();
    // Labels
    glColor3f(1, 1, 0.7f);
    glRasterPos2f(183, 315);
    const char* l1 = "LEY I";
    for (const char* c = l1; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
    glRasterPos2f(313, 315);
    const char* l2 = "LEY II";
    for (const char* c = l2; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
    glRasterPos2f(444, 315);
    const char* l3 = "LEY III";
    for (const char* c = l3; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);
    // Zona de salida
    glColor4f(0.5f, 0.5f, 0.5f, 0.4f);
    glBegin(GL_QUADS);
    glVertex2f(280, 0); glVertex2f(400, 0);
    glVertex2f(400, 110); glVertex2f(280, 110);
    glEnd();
}

// ============================================================
//  render  (SIN glutSwapBuffers — Game::render lo llama)
// ============================================================
void HouseScreen::render() {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // ---- Fondo animado ----
    int set = activeDoorSet();
    Texture& bg = frames[set][currentFrame];

    if (bg.isValid()) {
        glEnable(GL_TEXTURE_2D);
        bg.bind();
        glColor3f(1, 1, 1);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(0, 0);
        glTexCoord2f(1, 0); glVertex2f(800, 0);
        glTexCoord2f(1, 1); glVertex2f(800, 600);
        glTexCoord2f(0, 1); glVertex2f(0, 600);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }
    else {
        renderFallback();
    }

    // Helper interno (solo para este bloque)
    auto renderSpritePrompt = [&](Texture& tex, float cx, float by,
        float w, float h) {
            if (!tex.isValid()) return;
            glEnable(GL_TEXTURE_2D); tex.bind();
            glColor4f(1, 1, 1, 1);
            glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(cx - w / 2, by);
            glTexCoord2f(1, 0); glVertex2f(cx + w / 2, by);
            glTexCoord2f(1, 1); glVertex2f(cx + w / 2, by + h);
            glTexCoord2f(0, 1); glVertex2f(cx - w / 2, by + h);
            glEnd();
            glDisable(GL_TEXTURE_2D);
        };

    float BY = 40.0f;   // altura del botón sobre el suelo (ajusta segun sprite)

    int unlockedNear = nearestUnlockedDoor();
    int anyNear = nearestDoor();

    const float BUTTON_Y = 16.0f;   // centro X del boton Salir del sprite
    const float BUTTON_CX = 400.0f;    // Y inferior del boton Salir del sprite
    const float BUTTON_W = 160.0f;   // ancho del boton overlay
    const float BUTTON_H = 42.0f;    // alto del boton overlay

    // NO renderizar "Salir [E]" propio — ya esta en el sprite del fondo

    if (unlockedNear >= 0) {
        renderSpritePrompt(enterButtonTex, BUTTON_CX, BUTTON_Y, BUTTON_W, BUTTON_H);
    }
    else if (anyNear >= 0) {
        renderSpritePrompt(lockedTex, BUTTON_CX, BUTTON_Y, BUTTON_W, BUTTON_H);
    }
}