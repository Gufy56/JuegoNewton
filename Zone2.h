#pragma once
#include "Platform.h"
#include "Box.h"
#include "Player.h"
#include "Texture.h"
#include "BackgroundLayer.h"
#include <vector>

enum Zone2EqStage {
    Z2_EQ_NONE,
    Z2_EQ_FORCE,
    Z2_EQ_MASS,
    Z2_EQ_ACCEL,
    Z2_EQ_COMPLETE
};

class Zone2 {
public:
    static const int CART_INDEX = 0;
    static const int FIRST_HAY = 1;
    static const int MAX_BALES = 5;
    static const int TOTAL_BALES = 7;

    static int   balesOnCart;
    static float cartBaseMass;
    static float massPerBale;
    static bool  levelComplete;
    static float completionTimer;

    // Sprites de la carreta
    static Texture cartEmptyTex;    // canastaV_zona2.png  (0 fardos)
    static Texture cartFullTex;     // canastaC_zona2.png  (1+ fardos)
    static Texture wheelTex;        // llantas_zona2.png   (1 rueda, se renderiza x2)
    static float   wheelRotation;   // grados acumulados segun velocidad

    // Heno suelto
    static Texture hayTex;          // heno.png

    // Animacion de rebote al recibir heno
    static float cartLoadTimer;
    static float cartLoadOffset;

    // Bubble prompt compartido
    static Texture bubblePromptTex;

    // Fondos parallax de Zone2
    static BackgroundLayer bgSky;
    static BackgroundLayer bgCasa;
    static BackgroundLayer bgTrigoTrasero;
    static BackgroundLayer bgTrigoFrontal;

    // API publica
    static void init(std::vector<Platform>& platforms, std::vector<Box>& boxes);
    static void update(float dt, Player* player,
        std::vector<Platform>& platforms,
        std::vector<Box>& boxes);
    static void render(float cameraX, Player* player, std::vector<Box>& boxes);
    static void onKeyDown(unsigned char key);
    static void unlockNextDoor();

    // Sacar heno de la carreta (llamado desde Game::handlePickupDrop)
    // Retorna true si se saco un fardo
    static bool extractHayFromCart(Player* player, std::vector<Box>& boxes);

private:
    static Zone2EqStage eqStage;
    static float        eqTimer;
    static float        storyTimer;
    static bool         hasEverPushed;
    static bool         hasBaleDeposited;

    static void renderBubble(float cx, float cy, float w, float h, float alpha);
    static void renderArrow(float fx, float fy, float tx, float ty,
        float r, float g, float b, float alpha);
    static void renderForceArrow(float cartX, float cartY, float velX, float forceDir);
    static void renderMassBar(float cartX, float cartY);
    static void renderAccelArrow(float cartX, float cartY, float accel);
    static void renderEquationPanel();
    static void renderCompletionScreen();
    static void drawText(const char* txt, float x, float y,
        float r, float g, float b, float alpha, void* font = nullptr);
};