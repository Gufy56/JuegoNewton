#pragma once
#include "Texture.h"

// STEP_JUMP eliminado: en el mundo sin gravedad el jugador no puede
// saltar (espacio solo muestra cara sorprendida). El tutorial pasa
// directamente de Moverse → Correr → Cargar.
enum TutorialStep {
    STEP_MOVE = 0,
    STEP_SPRINT,
    STEP_ACTION,
    STEP_DONE
};

class TutorialOverlay {
public:
    static TutorialStep currentStep;

    static bool movedLeft, movedRight;
    static bool sprintedLeft, sprintedRight;
    static bool actioned;
    static bool appleInteracted;  // Game lo pone true cuando Newton toca la manzana

    static float pulseTimer, doneTimer;

    static Texture keyA_red, keyA_green;
    static Texture keyD_red, keyD_green;
    static Texture keyShift_red, keyShift_green;
    static Texture keyE_red, keyE_green;
    static Texture keyPlus;
    static Texture bubbleTex;

    static void init();
    static void onKeyDown(unsigned char key, bool shiftHeld);
    static void update(float dt, bool playerOnGround, bool playerIsCarrying);
    static void render();
    static bool isCompleted();

private:
    static void drawKey(Texture& tex, float cx, float cy, float w, float h);
    static void drawLabel(const char* text, float x, float y);
};