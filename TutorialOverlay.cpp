#include "TutorialOverlay.h"
#include "SceneManager.h"
#include "AudioManager.h"
#include <GL/freeglut.h>
#include <cmath>

// ============================================================
//  Definicion de estaticos
// ============================================================
TutorialStep TutorialOverlay::currentStep = STEP_MOVE;

bool TutorialOverlay::movedLeft = false;
bool TutorialOverlay::movedRight = false;
bool TutorialOverlay::sprintedLeft = false;
bool TutorialOverlay::sprintedRight = false;
bool TutorialOverlay::actioned = false;
bool TutorialOverlay::appleInteracted = false;

float TutorialOverlay::pulseTimer = 0.0f;
float TutorialOverlay::doneTimer = 0.0f;

Texture TutorialOverlay::keyA_red, TutorialOverlay::keyA_green;
Texture TutorialOverlay::keyD_red, TutorialOverlay::keyD_green;
Texture TutorialOverlay::keyShift_red, TutorialOverlay::keyShift_green;
Texture TutorialOverlay::keyE_red, TutorialOverlay::keyE_green;
Texture TutorialOverlay::keyPlus;
Texture TutorialOverlay::bubbleTex;

// ============================================================
//  init
// ============================================================
void TutorialOverlay::init() {
    keyA_red.load("assets/key_A_red.png");
    keyA_green.load("assets/key_A_green.png");
    keyD_red.load("assets/key_D_red.png");
    keyD_green.load("assets/key_D_green.png");
    keyShift_red.load("assets/key_Shift_red.png");
    keyShift_green.load("assets/key_Shift_green.png");
    keyE_red.load("assets/key_E_red.png");
    keyE_green.load("assets/key_E_green.png");
    keyPlus.load("assets/key_plus.png");
    bubbleTex.load("assets/prompt_bubble.png");

    currentStep = STEP_MOVE;
    movedLeft = false; movedRight = false;
    sprintedLeft = false; sprintedRight = false;
    actioned = false;
    appleInteracted = false;
    pulseTimer = 0.0f;
    doneTimer = 0.0f;
}

// ============================================================
//  onKeyDown
// ============================================================
void TutorialOverlay::onKeyDown(unsigned char key, bool shiftHeld) {
    switch (currentStep) {

    case STEP_MOVE:
        if (key == 'a' || key == 'A') movedLeft = true;
        if (key == 'd' || key == 'D') movedRight = true;
        if (movedLeft && movedRight) {
            currentStep = STEP_SPRINT;   // <- va directo a SPRINT, sin JUMP
            AudioManager::playAchieved();
        }
        break;

    case STEP_SPRINT:
        if (shiftHeld && (key == 'a' || key == 'A')) sprintedLeft = true;
        if (shiftHeld && (key == 'd' || key == 'D')) sprintedRight = true;
        if (sprintedLeft && sprintedRight) {
            currentStep = STEP_ACTION;
            AudioManager::playAchieved();
        }
        break;

    case STEP_ACTION:
        // Completado en update() cuando playerIsCarrying == true
        break;

    default: break;
    }
}

// ============================================================
//  update
// ============================================================
void TutorialOverlay::update(float dt, bool playerOnGround, bool playerIsCarrying) {
    pulseTimer += dt;

    // STEP_ACTION se completa cuando Newton levanta fisicamente una caja
    if (currentStep == STEP_ACTION && playerIsCarrying) {
        actioned = true;
        currentStep = STEP_DONE;
        AudioManager::playAchieved();
    }

    if (currentStep == STEP_DONE) {
        doneTimer += dt;
        // Sin auto-transicion: la escena cambia cuando Newton lanza la manzana
    }
}

// ============================================================
//  isCompleted
// ============================================================
bool TutorialOverlay::isCompleted() {
    return currentStep == STEP_DONE;
}

// ============================================================
//  Helpers
// ============================================================
void TutorialOverlay::drawKey(Texture& tex, float cx, float cy, float w, float h) {
    if (!tex.isValid()) return;
    glEnable(GL_TEXTURE_2D); tex.bind(); glColor4f(1, 1, 1, 1);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(cx - w / 2, cy - h / 2);
    glTexCoord2f(1, 0); glVertex2f(cx + w / 2, cy - h / 2);
    glTexCoord2f(1, 1); glVertex2f(cx + w / 2, cy + h / 2);
    glTexCoord2f(0, 1); glVertex2f(cx - w / 2, cy + h / 2);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}

void TutorialOverlay::drawLabel(const char* text, float x, float y) {
    glDisable(GL_TEXTURE_2D);
    glColor3f(1, 1, 1);
    glRasterPos2f(x, y);
    for (const char* c = text; *c; ++c)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
}

// ============================================================
//  render
//  Paneles: [Moverse A+D]   [Correr Shift+A+D]   [Cargar E]
// ============================================================
void TutorialOverlay::render() {
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    const float KS = 44.0f;
    const float PY = 56.0f;
    const float LY = PY - 40.0f;

    // Fondo semitransparente
    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, 0.5f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0);           glVertex2f(800, 0);
    glVertex2f(800, PY + KS / 2 + 10);  glVertex2f(0, PY + KS / 2 + 10);
    glEnd();

    float pulse = 0.88f + 0.12f * std::sin(pulseTimer * 5.0f);

    // ---- Panel 1: Moverse (A + D) ----
    {
        bool done = (currentStep > STEP_MOVE);
        bool doneA = done || movedLeft;
        bool doneD = done || movedRight;
        float sz = (currentStep == STEP_MOVE) ? KS * pulse : KS;
        drawKey(doneA ? keyA_green : keyA_red, 90.0f, PY, sz, sz);
        drawKey(doneD ? keyD_green : keyD_red, 144.0f, PY, sz, sz);
        drawLabel("Moverse", 95.0f, LY);
    }

    // ---- Panel 2: Correr (Shift + A  D) ----
    {
        bool doneAll = (currentStep > STEP_SPRINT);
        bool doneA = doneAll || sprintedLeft;
        bool doneD = doneAll || sprintedRight;
        bool doneSh = doneAll || sprintedLeft || sprintedRight;
        float sz = (currentStep == STEP_SPRINT) ? KS * pulse : KS;
        float shiftW = sz * 2.4f;

        drawKey(doneSh ? keyShift_green : keyShift_red, 362.0f, PY, shiftW, sz);
        drawKey(keyPlus, 424.0f, PY, 22.0f, sz * 0.55f);
        drawKey(doneA ? keyA_green : keyA_red, 460.0f, PY, sz, sz);
        drawKey(doneD ? keyD_green : keyD_red, 508.0f, PY, sz, sz);
        drawLabel("Correr", 382.0f, LY);
    }

    // ---- Panel 3: Cargar caja (E) ----
    {
        bool done = actioned || (currentStep > STEP_ACTION);
        float sz = (currentStep == STEP_ACTION) ? KS * pulse : KS;
        drawKey(done ? keyE_green : keyE_red, 680.0f, PY, sz, sz);
        drawLabel("Cargar (E)", 649.0f, LY);
    }

    // ---- Mensaje post-tutorial ----
    if (currentStep == STEP_DONE && !appleInteracted) {
        float alpha = std::min(1.0f, doneTimer * 2.0f);

        // El mensaje avanza en 3 etapas segun doneTimer
        const char* msg = "";
        float msgAlpha = alpha;

        if (doneTimer < 5.0f) {
            msg = "Ve hacia la derecha y busca el gran arbol al fondo del mundo";
            msgAlpha = alpha;
        }
        else if (doneTimer < 11.0f) {
            msg = " ¿Una manzana cae en un mundo sin gravedad? Acercate y presiona [E] para recogerla";
            msgAlpha = std::min((doneTimer - 5.0f) * 0.4f, 1.0f);
        }
        else {
            msg = "Con la manzana en mano, presiona [E] nuevamente para lanzarla al aire";
            msgAlpha = std::min((doneTimer - 11.0f) * 0.4f, 1.0f);
        }

        float bx1 = 60.0f, bx2 = 740.0f;
        float by1 = 524.0f, by2 = 574.0f;

        if (bubbleTex.isValid()) {
            glEnable(GL_TEXTURE_2D); bubbleTex.bind();
            glColor4f(1, 1, 1, msgAlpha * 0.92f);
        }
        else {
            glDisable(GL_TEXTURE_2D);
            glColor4f(0.05f, 0.05f, 0.2f, msgAlpha * 0.82f);
        }
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(bx1, by1);
        glTexCoord2f(1, 0); glVertex2f(bx2, by1);
        glTexCoord2f(1, 1); glVertex2f(bx2, by2);
        glTexCoord2f(0, 1); glVertex2f(bx1, by2);
        glEnd();
        glDisable(GL_TEXTURE_2D);

        glColor4f(1.0f, 0.95f, 0.3f, msgAlpha);
        glRasterPos2f(76.0f, by1 + 15.0f);
        for (const char* c = msg; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }
}