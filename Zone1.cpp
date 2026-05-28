#include "Zone1.h"
#include "HouseScreen.h"
#include "AudioManager.h"
#include "SceneManager.h"
#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>

// ============================================================
//  Constantes del nivel
// ============================================================
static const float Z1_FLOOR_TOP = 105.0f;
static const float Z1_FLOOR_CENTERY = 95.0f;
static const float FLOOR_WIDTH = 14000.0f;
static const float FLOOR_CENTER = 7000.0f;

static const float PLAYER_START_X = 200.0f;
static const float BOX_W = 55.0f;
static const float BOX_H = 55.0f;
static const float BOX_MASS = 4.0f;
static const float FRICTION_ICE = 0.998f;
static const float FRICTION_NORMAL = 0.92f;
static const float VEL_THRESHOLD = 0.4f;

// La caja rastreada debe llegar aqui para completar el nivel
static const float GOAL_X = 5000.0f;

// ============================================================
//  Definicion de estaticos
// ============================================================
bool  Zone1::iceFloor = true;
bool  Zone1::gravityOn = true;
float Zone1::floorY = Z1_FLOOR_TOP;
bool  Zone1::cameraFollowBox = false;
int   Zone1::trackedBoxIndex = 0;
bool  Zone1::levelComplete = false;
float Zone1::completionTimer = 0.0f;

Texture Zone1::bubblePromptTex;

VelocityTrailPoint Zone1::trail[Zone1::TRAIL_MAX] = {};
int   Zone1::trailHead = 0;
float Zone1::trailTimer = 0.0f;

EquationStage Zone1::eqStage = EQ_NONE;
float         Zone1::eqTimer = 0.0f;
bool          Zone1::hasEverPushed = false;

// Nuevos estaticos en Zone1.cpp:
static float storyTimer = 0.0f;  // timer global del nivel
static bool  gKeyHinted = false; // ya se mostro el hint de [G]
static bool  gKeyUsed = false; // jugador presiono G
static bool  boxEverMoved = false; // la caja se movio al menos una vez

// ============================================================
//  init
// ============================================================
void Zone1::init(std::vector<Platform>& platforms, std::vector<Box>& boxes) {
    platforms.clear();
    boxes.clear();

    platforms.push_back(Platform(FLOOR_CENTER, Z1_FLOOR_CENTERY, FLOOR_WIDTH, 20.0f, false));
    platforms.push_back(Platform(-10, 300, 20, 600, false));
    platforms.push_back(Platform(5300, 300, 20, 600, false));  // pared derecha

    // Caja principal (trackeada por la camara)
    boxes.push_back(Box(450, Z1_FLOOR_TOP + BOX_H / 2, BOX_W, BOX_H, BOX_MASS, true));
    boxes[0].friction = FRICTION_ICE;

    // Cajas adicionales para interaccion
    boxes.push_back(Box(900, Z1_FLOOR_TOP + BOX_H / 2, BOX_W, BOX_H, BOX_MASS * 1.5f, true));
    boxes.push_back(Box(1400, Z1_FLOOR_TOP + BOX_H / 2, BOX_W, BOX_H, BOX_MASS * 0.6f, true));
    boxes.push_back(Box(2200, Z1_FLOOR_TOP + BOX_H / 2, BOX_W, BOX_H, BOX_MASS * 2.5f, true));

    // Todas las cajas comienzan con friccion de hielo
    for (auto& b : boxes) b.friction = FRICTION_ICE;

    iceFloor = true;
    cameraFollowBox = false;
    trackedBoxIndex = 0;
    levelComplete = false;
    completionTimer = 0.0f;
    eqStage = EQ_NONE;
    eqTimer = 0.0f;
    trailHead = 0;
    trailTimer = 0.0f;
    hasEverPushed = false;

    for (int i = 0; i < TRAIL_MAX; i++) trail[i] = { 0, 0, 0 };

    // Textura de burbuja compartida con HouseScreen
    bubblePromptTex.load("assets/prompt_bubble.png");
    storyTimer = 0.0f;
    gKeyHinted = false;
    gKeyUsed = false;
    boxEverMoved = false;
    hasEverPushed = false;
}

// ============================================================
//  onKeyDown
// ============================================================
void Zone1::onKeyDown(unsigned char key) {
    if (key == 'g' || key == 'G') { iceFloor = !iceFloor; gKeyUsed = true; }
    if (key == 'c' || key == 'C') { cameraFollowBox = !cameraFollowBox; }
}

// ============================================================
//  update
// ============================================================
void Zone1::update(float dt, Player* player,
    std::vector<Platform>& platforms,
    std::vector<Box>& boxes) {
    if (boxes.empty() || !player) return;
    if (levelComplete) {
        completionTimer += dt;
        if (completionTimer >= 4.5f) {
            HouseScreen::law2Unlocked = true;
            HouseScreen::unlockDoor(1);
            SceneManager::setScene(SCENE_MAP);
        }
        return;
    }

    // Aplicar friccion segun modo a TODAS las cajas
    float currentFriction = iceFloor ? FRICTION_ICE : FRICTION_NORMAL;
    for (auto& b : boxes) b.friction = currentFriction;

    Box& trackedBox = boxes[trackedBoxIndex];

    // ---- Estela de velocidad (solo caja trackeada) ----
    trailTimer += dt;
    const float TRAIL_INTERVAL = 0.04f;
    if (trailTimer >= TRAIL_INTERVAL &&
        std::abs(trackedBox.velocityX) > VEL_THRESHOLD) {
        trailTimer = 0.0f;
        trail[trailHead] = { trackedBox.x, trackedBox.y, 1.0f };
        trailHead = (trailHead + 1) % TRAIL_MAX;
    }
    for (int i = 0; i < TRAIL_MAX; i++) {
        if (trail[i].opacity > 0.0f) {
            trail[i].opacity -= dt * 1.6f;
            if (trail[i].opacity < 0.0f) trail[i].opacity = 0.0f;
        }
    }

 /*   // ---- Deteccion de empuje ----
    bool playerNearTracked = std::abs(player->x - trackedBox.x)
        < (player->width / 2 + trackedBox.width / 2 + 10.0f);
    bool playerPushing = player->isPushing && playerNearTracked;

    if (playerPushing && !hasEverPushed) {
        hasEverPushed = true;
    }*/

    // ---- Progresion de ecuacion ----
    storyTimer += dt;
    bool moving = std::abs(trackedBox.velocityX) > VEL_THRESHOLD;
    bool playerPushingBox = player->isPushing &&
        std::abs(player->x - trackedBox.x) < (player->width / 2 + trackedBox.width / 2 + 12.0f);

    if (moving && !boxEverMoved) boxEverMoved = true;
    if (playerPushingBox && !hasEverPushed) hasEverPushed = true;

    switch (eqStage) {
    case EQ_NONE:
        // Avanza cuando la caja se mueve O el jugador lleva 8s sin hacer nada
        if (moving || storyTimer > 8.0f) {
            eqStage = EQ_VELOCITY; eqTimer = 0.0f;
        }
        break;
    case EQ_VELOCITY:
        eqTimer += dt;
        // Despues de 5s observando avanzar (o 12s globales), mostrar el hint de G
        if (!gKeyHinted && eqTimer > 5.0f) gKeyHinted = true;
        // Avanza al presionar G o al llevar 15s en este estado
        if (gKeyUsed || eqTimer > 15.0f) {
            eqStage = EQ_FORCE; eqTimer = 0.0f;
        }
        break;
    case EQ_FORCE:
        eqTimer += dt;
        // Avanza cuando la caja viaja sola 4s despues de soltar
        // o tras 15s en este estado
        if ((!playerPushingBox && moving && eqTimer > 4.0f) || eqTimer > 15.0f) {
            eqStage = EQ_COMPLETE; eqTimer = 0.0f;
        }
        break;
    case EQ_COMPLETE:
        eqTimer += dt;
        break;
    }

    // ---- Completar nivel ----
    if (!levelComplete && eqStage == EQ_COMPLETE && trackedBox.x > GOAL_X) {
        levelComplete = true;
        completionTimer = 0.0f;
    }
}

// ============================================================
//  Helpers de render
// ============================================================
void Zone1::drawBitmapString(const char* txt, float x, float y,
    float r, float g, float b, float alpha, void* font) {
    glColor4f(r, g, b, alpha);
    glRasterPos2f(x, y);
    void* f = font ? font : GLUT_BITMAP_HELVETICA_18;
    for (const char* c = txt; *c; ++c)
        glutBitmapCharacter(f, *c);
}

// Dibuja el sprite de burbuja (o quad semitransparente si no hay sprite)
void Zone1::renderBubble(float cx, float cy, float w, float h, float alpha) {
    glColor4f(1, 1, 1, alpha);
    if (bubblePromptTex.isValid()) {
        glEnable(GL_TEXTURE_2D);
        bubblePromptTex.bind();
    }
    else {
        glDisable(GL_TEXTURE_2D);
        glColor4f(0.05f, 0.05f, 0.15f, alpha * 0.85f);
    }
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(cx - w / 2, cy);
    glTexCoord2f(1, 0); glVertex2f(cx + w / 2, cy);
    glTexCoord2f(1, 1); glVertex2f(cx + w / 2, cy + h);
    glTexCoord2f(0, 1); glVertex2f(cx - w / 2, cy + h);
    glEnd();
    if (bubblePromptTex.isValid()) glDisable(GL_TEXTURE_2D);
}

void Zone1::renderArrow(float fx, float fy, float tx, float ty,
    float r, float g, float b, float alpha) {
    glDisable(GL_TEXTURE_2D);
    glColor4f(r, g, b, alpha);
    glLineWidth(3.0f);
    glBegin(GL_LINES); glVertex2f(fx, fy); glVertex2f(tx, ty); glEnd();
    // Cabeza
    float dx = tx - fx, dy = ty - fy;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) return;
    float nx = dx / len, ny = dy / len;
    float px = -ny * 6.0f, py = nx * 6.0f;
    glBegin(GL_TRIANGLES);
    glVertex2f(tx, ty);
    glVertex2f(tx - nx * 12 + px, ty - ny * 12 + py);
    glVertex2f(tx - nx * 12 - px, ty - ny * 12 - py);
    glEnd();
    glLineWidth(1.0f);
}

void Zone1::renderFloorLabel() {
    // Franja inferior con modo actual
    glDisable(GL_TEXTURE_2D);
    float barH = 22.0f;
    if (iceFloor) glColor4f(0.50f, 0.76f, 0.92f, 0.70f);
    else          glColor4f(0.38f, 0.25f, 0.12f, 0.70f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(800, 0); glVertex2f(800, barH); glVertex2f(0, barH);
    glEnd();

    const char* modeText = iceFloor ? "Modo: HIELO  (sin friccion)  [G] cambiar"
        : "Modo: SUELO  (con friccion)  [G] cambiar";
    drawBitmapString(modeText, 8, 5, 1, 1, 1, 0.9f, GLUT_BITMAP_HELVETICA_12);

    const char* camText = cameraFollowBox ? "[C] Camara: siguiendo la CAJA"
        : "[C] Camara: siguiendo a NEWTON";
    drawBitmapString(camText, 550, 5, 1, 1, 0.4f, 0.9f, GLUT_BITMAP_HELVETICA_12);
}

void Zone1::renderVelocityTrail(float cameraX) {
    glDisable(GL_TEXTURE_2D);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(-cameraX, 0, 0);

    for (int i = 0; i < TRAIL_MAX; i++) {
        float op = trail[i].opacity;
        if (op <= 0.01f) continue;
        float sz = 20.0f * op;
        float tx = trail[i].x, ty = trail[i].y;
        glColor4f(0.25f, 0.68f, 1.0f, op * 0.65f);
        glBegin(GL_QUADS);
        glVertex2f(tx - sz / 2, ty - sz / 2); glVertex2f(tx + sz / 2, ty - sz / 2);
        glVertex2f(tx + sz / 2, ty + sz / 2); glVertex2f(tx - sz / 2, ty + sz / 2);
        glEnd();
    }
}

void Zone1::renderForceInfo(float screenBoxX, float screenBoxY, float velX) {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();   // pantalla

    if (std::abs(velX) < VEL_THRESHOLD) return;

    float dir = (velX > 0) ? 1.0f : -1.0f;
    float arrowLen = std::min(std::abs(velX) * 9.0f, 90.0f);
    float ay = screenBoxY + 50.0f;   // sobre la caja

    // Burbuja de fondo detras de la flecha
    float bubW = arrowLen + 80.0f;
    float bubX = screenBoxX + dir * (arrowLen / 2.0f);
    renderBubble(bubX, ay - 28.0f, bubW, 58.0f, 0.78f);

    // Flecha de velocidad
    renderArrow(screenBoxX, ay,
        screenBoxX + dir * arrowLen, ay,
        0.3f, 0.8f, 1.0f, 1.0f);

    // Texto de velocidad encima de la burbuja
    char buf[40];
    std::snprintf(buf, sizeof(buf), "v = %.2f u/s", std::abs(velX));
    float textX = (dir > 0) ? screenBoxX - 10.0f : screenBoxX - 70.0f;
    drawBitmapString(buf, textX, ay + 10.0f, 1.0f, 1.0f, 1.0f, 1.0f,
        GLUT_BITMAP_HELVETICA_12);
}

void Zone1::renderEquationPanel() {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    float fadeIn = std::min(eqTimer * 1.5f, 1.0f);
    float panH = 0.0f;
    switch (eqStage) {
    case EQ_NONE:     panH = 52.0f;  break;
    case EQ_VELOCITY: panH = 68.0f;  break;
    case EQ_FORCE:    panH = 68.0f;  break;
    case EQ_COMPLETE: panH = 106.0f; break;
    }
    float panBot = 600.0f - panH;
    renderBubble(400.0f, panBot, 760.0f, panH, 0.90f);

    switch (eqStage) {
    case EQ_NONE:
        drawBitmapString("Empuja la caja marcada con -> con [A] o [D] y sueltala — observa que ocurre",
            56, panBot + 20, 0.95f, 0.95f, 0.95f, 0.9f, GLUT_BITMAP_HELVETICA_12);
        break;
    case EQ_VELOCITY:
        drawBitmapString("¡La caja sigue moviendose sola! Esto es INERCIA: un cuerpo en movimiento continua moviendose.",
            28, panBot + 46, 0.4f, 0.9f, 1.0f, fadeIn, GLUT_BITMAP_HELVETICA_12);
        if (gKeyHinted)
            drawBitmapString("[G] Alterna entre HIELO y SUELO — empuja la caja en cada modo y nota la diferencia",
                38, panBot + 28, 1.0f, 0.9f, 0.3f, fadeIn, GLUT_BITMAP_HELVETICA_12);
        else
            drawBitmapString("Suelta la caja y observa cuanto tiempo sigue deslizandose...",
                158, panBot + 28, 0.9f, 0.9f, 0.9f, fadeIn * 0.85f, GLUT_BITMAP_HELVETICA_12);
        drawBitmapString("[C] Alterna la camara entre Newton y la caja -> para seguirla de cerca",
            78, panBot + 10, 0.8f, 0.8f, 0.8f, fadeIn * 0.75f, GLUT_BITMAP_HELVETICA_12);
        break;
    case EQ_FORCE:
        drawBitmapString("En el SUELO la friccion frena la caja. En el HIELO casi nada la detiene.",
            82, panBot + 46, 0.4f, 1.0f, 0.5f, fadeIn, GLUT_BITMAP_HELVETICA_12);
        drawBitmapString("La FRICCION es una fuerza que se opone al movimiento — por eso la caja se detiene.",
            34, panBot + 28, 0.9f, 0.9f, 0.9f, fadeIn * 0.85f, GLUT_BITMAP_HELVETICA_12);
        drawBitmapString("Usa [G] para volver al hielo y [C] para seguir la caja con la camara",
            106, panBot + 10, 0.8f, 0.8f, 0.8f, fadeIn * 0.75f, GLUT_BITMAP_HELVETICA_12);
        break;
    case EQ_COMPLETE:
    {
        float pulse = 0.88f + 0.12f * std::sin(eqTimer * 2.5f);
        drawBitmapString("PRIMERA LEY DE NEWTON  (Ley de Inercia):",
            206, panBot + 84, 1.0f, 0.9f, 0.2f, pulse, GLUT_BITMAP_HELVETICA_18);
        drawBitmapString("\"Un cuerpo en movimiento permanece en movimiento",
            152, panBot + 64, 1.0f, 1.0f, 1.0f, pulse * 0.95f, GLUT_BITMAP_HELVETICA_12);
        drawBitmapString("a menos que una fuerza externa actue sobre el.\"",
            170, panBot + 50, 1.0f, 1.0f, 1.0f, pulse * 0.95f, GLUT_BITMAP_HELVETICA_12);
        drawBitmapString("Empuja la caja -> hasta la linea DORADA de la META para completar el nivel",
            82, panBot + 30, 0.9f, 0.9f, 0.9f, pulse * 0.8f, GLUT_BITMAP_HELVETICA_12);
        drawBitmapString(levelComplete ? "Regresando a la casa de Newton..."
            : "[C] = camara de la caja  |  [G] = alternar hielo/suelo",
            152, panBot + 12, 0.8f, 0.8f, 0.8f, pulse * 0.75f, GLUT_BITMAP_HELVETICA_12);
    }
    break;
    }
}

void Zone1::renderCompletionScreen() {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glDisable(GL_TEXTURE_2D);

    // Overlay oscuro
    glColor4f(0, 0, 0, std::min(completionTimer * 0.5f, 0.7f));
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(800, 0);
    glVertex2f(800, 600); glVertex2f(0, 600);
    glEnd();

    float alpha = std::min(completionTimer * 1.2f, 1.0f);
    float pulse = 0.85f + 0.15f * std::sin(completionTimer * 3.0f);

    renderBubble(400, 290, 520, 90, alpha * 0.95f);
    drawBitmapString("¡Ley descubierta!", 280, 338, 1.0f, 0.9f, 0.2f,
        alpha * pulse, GLUT_BITMAP_TIMES_ROMAN_24);
    drawBitmapString("PRIMERA LEY: La inercia existe.", 255, 312, 1, 1, 1,
        alpha, GLUT_BITMAP_HELVETICA_18);
    drawBitmapString("La Ley II se ha desbloqueado en la casa de Newton.",
        160, 292, 0.8f, 0.9f, 1.0f, alpha * 0.9f, GLUT_BITMAP_HELVETICA_12);
}

// ============================================================
//  render
// ============================================================
void Zone1::render(float cameraX, Player* player, std::vector<Box>& boxes) {
    // ---- Marcador pulsante sobre la caja rastreada ----
    if (!boxes.empty()) {
        Box& tb = boxes[trackedBoxIndex];
        float sx = tb.x - cameraX;
        float sy = tb.y + tb.height / 2.0f + 8.0f;
        float pulse = 0.7f + 0.3f * std::sin(storyTimer * 4.0f);

        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glDisable(GL_TEXTURE_2D);
        glColor4f(1.0f, 0.88f, 0.1f, pulse);
        // Triangulo apuntando hacia abajo
        glBegin(GL_TRIANGLES);
        glVertex2f(sx, sy);
        glVertex2f(sx - 9, sy + 16);
        glVertex2f(sx + 9, sy + 16);
        glEnd();
        // Texto ► debajo del triangulo
        glRasterPos2f(sx - 4, sy - 6);
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, '>');
    }
    // 1. Estela de velocidad (usa coordenadas de mundo via cameraX)
    renderVelocityTrail(cameraX);

    // 2. Flechas de velocidad para TODAS las cajas visibles
    if (eqStage >= EQ_VELOCITY) {
        for (int i = 0; i < (int)boxes.size(); i++) {
            float screenX = boxes[i].x - cameraX;
            if (screenX < -80.0f || screenX > 880.0f) continue;
            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();
            renderForceInfo(screenX, boxes[i].y, boxes[i].velocityX);
        }
    }

    // 3. Panel de ecuacion + label de modo + completar nivel
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    renderEquationPanel();
    renderFloorLabel();
    if (levelComplete) renderCompletionScreen();
}