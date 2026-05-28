#pragma once
#include "Texture.h"
#include "BackgroundLayer.h"

class TitleScreen {
public:

    static void init();
    static void update(float dt);
    static void render();
    static void keyDown(unsigned char key);
    static void mouseClick(int button, int state, int x, int y);

private:

    // ---- Fondo ----
    static BackgroundLayer cloudsBackLayer;
    static BackgroundLayer mountainsLayer;
    static BackgroundLayer cloudsForwardLayer;
    static BackgroundLayer grassLayer;
    static float bgScroll;

    // ---- Texturas de Newton ----
    static Texture newtonBodyTexture;    // idle.png
    static Texture newtonHeadTexture;    // head_idle.png
    static Texture newtonPointTexture;   // newton_point.png  (cuerpo apuntando, sin cabeza)
    static Texture newtonRun1Texture;    // run1.png
    static Texture newtonRun2Texture;    // run2.png
    static Texture newtonRun3Texture;    // run3.png
    static Texture buttonTexture;

    // ---- Posicion y estado de Newton ----
    static float newtonX;
    static float newtonY;
    static bool  newtonArrived;   // termino de caminar?

    // ---- Animacion de caminar ----
    static float walkAnimTimer;
    static int   walkFrame;
    static int   walkSequence[4];

    // ---- Animacion idle ----
    static float idleTimer;
    static float headOffsetY;
    static float headRotation;

    // ---- Idle timeout → pointing ----
    static float idleTimeout;
    static bool  newtonPointing;
    static float pointingTimer;

    // ---- Boton ----
    static float buttonPulse;
    static bool  buttonHovered;

    // ---- Helpers ----
    static void renderBackground();
    static void renderTitle();   // descomenta cuando tengas el sprite del titulo
    static void renderButton();
    static void renderNewton();
    static void renderText(const char* text, float x, float y, float scale,
        float r, float g, float b);
    static bool isMouseOverButton(int mx, int my);
};