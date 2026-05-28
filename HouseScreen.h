#pragma once
#include "Texture.h"
#include "SceneManager.h"

class HouseScreen {
public:
    // ---- Progreso de leyes (Game las escribe) ----
    static bool law1Unlocked;
    static bool law2Unlocked;
    static bool law3Unlocked;

    // ---- Posicion de Newton en la casa ----
    static float newtonX;
    static float newtonVelX;

    // ---- API publica ----
    static void init();
    static void update(float dt);
    static void render();
    static void onInteract();
    static void moveLeft();
    static void moveRight();
    static void stopMoving();
    static void loadTextures();
    static void unlockDoor(int index) {
        if (index >= 0 && index < 3) {
            doors[index].unlocked = true;
            // Sincronizar el flag global correspondiente
            if (index == 0) law1Unlocked = true;
            if (index == 1) law2Unlocked = true;
            if (index == 2) law3Unlocked = true;
        }
    }

private:
    // ---- Animacion del fondo (6 frames x 3 sets de puertas) ----
    // frames[0] = solo puerta 1 desbloqueada  (interior_casa_puerta1_X.png)
    // frames[1] = puertas 1+2                 (interior_casa_puerta2_X.png)
    // frames[2] = las 3 puertas               (interior_casa_puerta3_X.png)
    static Texture frames[3][6];
    static float   frameTimer;
    static int     currentFrame;
    static const float FRAME_TIME;   // 0.5 s por fotograma

    // ---- Sprite del boton "Entrar [E]" ----
    static Texture enterButtonTex;   // entrar_e.png (opcional)
    static Texture bubbleTex;      // nube o burbuja para prompts
    static Texture lockedTex;      // candado o "bloqueado"

    // ---- Estado de movimiento ----
    static const float MOVE_SPEED;
    static const float FRICTION;

    // ---- Puertas ----
    struct Door {
        float     cx;       // centro X en pantalla
        float     range;    // radio de interaccion
        GameScene target;
        bool      unlocked;
    };
    static Door doors[3];

    // ---- Timer del pulso del prompt ----
    static float promptTimer;

    // ---- Helpers ----
    static int  nearestDoor();           // cualquier puerta cercana (-1 si ninguna)
    static int  nearestUnlockedDoor();   // solo desbloqueadas
    static bool nearExit();
    static int  activeDoorSet();         // 0/1/2 segun leyes desbloqueadas
    static void renderPrompt(float x, float y);
    static void renderFallback();
};