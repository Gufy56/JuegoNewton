#pragma once
#include "Platform.h"
#include "Box.h"
#include "Player.h"
#include "Texture.h"
#include <vector>

enum EquationStage {
    EQ_NONE,
    EQ_VELOCITY,
    EQ_FORCE,
    EQ_COMPLETE
};

struct VelocityTrailPoint {
    float x, y;
    float opacity;
};

class Zone1 {
public:
    static void init(std::vector<Platform>& platforms, std::vector<Box>& boxes);
    static void update(float dt, Player* player,
        std::vector<Platform>& platforms,
        std::vector<Box>& boxes);
    static void render(float cameraX, Player* player, std::vector<Box>& boxes);
    static void onKeyDown(unsigned char key);

    // ---- Estado publico ----
    static bool  iceFloor;
    static bool  gravityOn;
    static float floorY;

    // ---- Camara ----
    static bool cameraFollowBox;    // true = sigue la caja rastreada
    static int  trackedBoxIndex;    // indice de la caja a seguir (siempre boxes[0])

    // ---- Completar nivel ----
    static bool  levelComplete;
    static float completionTimer;

    // ---- Bubble prompt (cargado en init) ----
    static Texture bubblePromptTex;
    static EquationStage eqStage;
    static float         eqTimer;

private:
    static const int TRAIL_MAX = 24;
    static VelocityTrailPoint trail[24];
    static int   trailHead;
    static float trailTimer;

    //static EquationStage eqStage;
    //static float         eqTimer;
    static bool          hasEverPushed;

    static void renderFloorLabel();
    static void renderVelocityTrail(float cameraX);
    static void renderBubble(float cx, float cy, float w, float h, float alpha);
    static void renderArrow(float fromX, float fromY, float toX, float toY,
        float r, float g, float b, float alpha);
    static void renderForceInfo(float boxX, float boxY, float velX);
    static void renderEquationPanel();
    static void renderCompletionScreen();
    static void drawBitmapString(const char* txt, float x, float y,
        float r, float g, float b, float alpha,
        void* font = nullptr);
};