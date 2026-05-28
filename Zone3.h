#pragma once
#include "Platform.h"
#include "Box.h"
#include "Player.h"
#include "Texture.h"
#include "BackgroundLayer.h"
#include <vector>

// ============================================================
//  Etapas de la ecuacion
// ============================================================
enum Zone3EqStage {
    Z3_EQ_NONE,       // Pantalla inicial: ve a la cuna
    Z3_EQ_CRADLE_1,   // Esfera suelta
    Z3_EQ_CRADLE_2,   // Esfera 5 sale disparada
    Z3_EQ_CART,       // Newton sube al carrito
    Z3_EQ_COMPLETE    // F12 = -F21 revelada
};

// ============================================================
//  Estados de la Cuna de Newton
// ============================================================
enum CradleState {
    CRADLE_IDLE,          // en reposo, esperando al jugador
    CRADLE_SWINGING_IN,   // esfera 1 baja hacia el centro (0.8s)
    CRADLE_IMPACT,        // frame de impacto (instantaneo)
    CRADLE_SWINGING_OUT,  // esfera 5 sale hacia la derecha (0.8s)
    CRADLE_OSCILLATING,   // pendulacion con amortiguamiento
    CRADLE_DONE           // completo, Newton puede seguir
};

// ============================================================
class Zone3 {
public:
    // ---- API publica ----
    static void init(std::vector<Platform>& platforms, std::vector<Box>& boxes);
    static void update(float dt, Player* player,
        std::vector<Platform>& platforms,
        std::vector<Box>& boxes);
    static void render(float cameraX, Player* player, std::vector<Box>& boxes);
    static void onKeyDown(unsigned char key);

    // Llamado desde Game::handlePickupDrop — retorna true si consumio la accion
    static bool tryInteract(Player* player, std::vector<Box>& boxes, int& carriedBoxIndex);

    // ---- Estado visible desde Game ----
    static bool  levelComplete;
    static float completionTimer;

    // ---- Cuna de Newton ----
    static CradleState cradleState;
    static float       cradleTimer;
    static float       angle1;     // angulo esfera izquierda (rad, negativo = elevada)
    static float       angle5;     // angulo esfera derecha  (rad, positivo = fuera)

    // ---- Carrito ----
    static bool  newtonOnCart;     // true mientras Newton esta montado
    static float cartX;            // posicion del carrito en el mundo
    static float cartVelX;         // velocidad del carrito
    static int   throwCount;       // veces que Newton ha lanzado desde el carrito
    static bool  showImpactArrows; // muestra flechas F12/F21 un momento tras el lanzamiento
    static float impactArrowTimer;
    static float narrativeTimer;

    // ---- Fondos ----
    static BackgroundLayer bgLab;
    static BackgroundLayer bgEstantes;
    static BackgroundLayer bgSuelo;

    // ---- Texturas (todas opcionales, fallback a quads) ----
    static Texture cradleFrameTex;
    static Texture sphereTex;
    static Texture cartRideTex;
    static Texture bubbleTex;

    // ---- Etapa visible (Game la lee para initZone3) ----
    static Zone3EqStage eqStage;

private:
    static float eqTimer;
    static float storyTimer;
    static bool  cradleActivated;
    static bool  cartBoarded;
   // static float narrativeTimer;   // controla cuanto tiempo muestra cada mensaje

    // Constantes de la cuna
    static const float CRADLE_X;
    static const float CRADLE_PIVOT_Y;
    static const float STRING_LEN;
    static const float SPHERE_R;
    static const float SPHERE_SPACING;
    static const float MAX_ANGLE;

    // Constantes del carrito
    static const float CART_START_X;
    static const float CART_W;
    static const float CART_H;
    static const float GOAL_X;
    static const float THROW_VEL;       // velocidad X de la caja lanzada
    static const float REACTION_FORCE;  // impulso al carrito por lanzamiento

    // ---- Helpers de render ----
    static void renderCradle(float cameraX);
    static void renderCart(float cameraX, Player* player);
    static void renderEquationPanel();
    static void renderCompletionScreen();
    static void renderBubble(float cx, float cy, float w, float h, float alpha);
    static void renderArrow(float fx, float fy, float tx, float ty,
        float r, float g, float b, float alpha);
    static void renderCircle(float cx, float cy, float radius,
        float r, float g, float b, float alpha, bool filled = true);
    static void drawText(const char* txt, float x, float y,
        float r, float g, float b, float alpha, void* font = nullptr);
};