#pragma once
#include "Player.h"
#include "Platform.h"
#include "BackgroundLayer.h"
#include "SceneManager.h"
#include "TitleScreen.h"
#include "TutorialOverlay.h"
#include "AudioManager.h"
#include "Box.h"
#include "Texture.h"
#include <vector>
#include <cmath>

// ============================================================
//  FloatingHouse
//  isWorldSpace=false  -> parallax de PANTALLA (chica / mediana)
//  isWorldSpace=true   -> coordenadas de MUNDO  (grande, cae al suelo real)
// ============================================================
struct FloatingHouse {
    float worldX;         // X base para el calculo de parallax
    float screenY;        // Y de pantalla  (o Y de mundo si isWorldSpace)
    float floatTimer;
    float floatAmp;
    float floatSpeed;
    float width, height;
    int   spriteType;     // 0=chica  1=mediana  2=grande

    float parallaxFactor; // fraccion del scroll de camara que aplica
    bool  isWorldSpace;   // renderiza con la transformacion del mundo

    bool  isFalling;
    float fallDelay;      // segundos de espera antes de empezar a caer
    float fallDelayTimer;
    float fallVelocity;
    bool  hasLanded;
    bool  justLanded;     // true UN solo frame al aterrizar (dispara sonido)

    // dt = 0.016f  |  worldFloorTop = y superior del suelo del mundo (~105)
    void update(bool gravityOn, float dt, float worldFloorTop);
};

// ============================================================
//  Manzana - maquina de estados
// ============================================================
enum AppleState {
    APPLE_HIDDEN,      // invisible (antes de completar tutorial)
    APPLE_ON_TREE,     // colgando del arbol, sin fisica
    APPLE_FALLING,     // cayendo del arbol al suelo (animacion)
    APPLE_ON_GROUND,   // en el suelo, glow activo, recogible
    APPLE_CARRIED,     // Newton la carga
    APPLE_IN_FLIGHT,   // lanzada (evento de gravedad disparado)
    APPLE_DONE         // ya cumplio su funcion
};

struct Apple {
    float x, y;
    float velocityX, velocityY;
    float width, height;
    AppleState state;
    float glowRotation;
    float glowTimer;
    float stateTimer;   // timer para transiciones de estado
};

// ============================================================
//  Secuencia dramatica de la gravedad
// ============================================================
enum GravitySeqState {
    GRAV_IDLE,          // normal, sin evento
    GRAV_SURPRISED,     // Newton sorprendido, pausa (1.5 s)
    GRAV_SHAKE,         // shake + temblor.mp3 (0.8 s)
    GRAV_FALL,          // casas caen + suspenso (5 s)
    GRAV_POST           // todo terminado - aqui va la nueva musica
};

// ============================================================
class Game {
public:
    static Player* player;

    static void init();
    static void update(int value);
    static void render();
    static void keyDown(unsigned char key, int x, int y);
    static void keyUp(unsigned char key, int x, int y);
    static void mouseClick(int button, int state, int x, int y);
    static void mouseMove(int x, int y);
    static void specialKeyDown(int key, int x, int y);
    static void specialKeyUp(int key, int x, int y);

    static std::vector<Platform> platforms;
    static std::vector<Box>      boxes;
    static float cameraX;

    static BackgroundLayer cloudsBackLayer, mountainsLayer;
    static BackgroundLayer cloudsForwardLayer, grassLayer;
    static bool shiftPressed;
    static int tutorialWallIndex;

    // ---- Gravedad global ----
    static bool            gravityEnabled;
    static float           cameraShakeTimer;
    static float           cameraShakeIntensity;
    static GravitySeqState gravitySeqState;
    static float           gravitySeqTimer;

    // ---- Casas flotantes ----
    static std::vector<FloatingHouse> floatingHouses;
    static Texture houseChicaTex;
    static Texture houseMedianaTex;
    static Texture houseGrandeTex;

    // ---- Arbol y manzana ----
    static Texture treeTex;
    static Texture questionMarkTex;   // "?" sobre Newton (sprite opcional)
    static float   treeX, treeY, treeSize;
    static Apple   apple;
    static Texture appleTex;
    static Texture appleGlowTex;

    // ---- Fade de musica tras tutorial ----
    static float musicFadeTimer;      // 0..2s de fade-out al completar tutorial
    static bool  musicFadeStarted;
    static bool casasMusicStarted;
    // Permite resetear el mundo al cambiar de zona
    static void resetWorld();
    static void initZone1();
    static void initZone2();
    static void initZone3();

private:
    static void initGameWorld();
    static void updateGameWorld();
    static void renderGameWorld();
    static void resolvePlayerBoxCollisions();
    static void resolveBoxBoxCollisions();
    static void handlePickupDrop();
    static void updateFatigueSystem(float dt);
    static void updateApple(float dt);
    static void renderApple();
    static void renderHouses();
    static void updateHouses(float dt);
    static void triggerGravityEvent();  // inicia la secuencia dramatica
    static void restoreTutorialWorld();
    // En la sección private, junto a los otros statics:
    static void renderCredits();

    static bool  gameWorldReady;
    static int   carriedBoxIndex;
    static float heavyPushTimer;
    static bool  fatigueActive;
    static float fatigueTimer;
    static int   fatigueStep;
    static int   currentPushedBoxIndex;
    static float floorImpactCooldown;  // evita multiples sonidos de impacto
    static float questionMarkTimer;    // muestra "?" sobre Newton
    static float savedWorldX;   // posicion del mundo al entrar a la casa
    static float savedWorldY;
    static bool  inHouse;           // true mientras esta en SCENE_MAP
    static float gravityNarrativeTimer;
    static int   gravityNarrativeStage;  // 0-5 etapas de revelacion
    static float creditsTimer;
};