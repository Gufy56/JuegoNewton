#include "Game.h"
#include "AudioManager.h"
#include <GL/freeglut.h>
#include <cmath>
#include <algorithm>
#include "HouseScreen.h"
#include "Zone1.h"
#include "Zone2.h"
#include "Zone3.h"

// ============================================================
//  Definicion de estaticos
// ============================================================
Player* Game::player = nullptr;
std::vector<Platform> Game::platforms;
std::vector<Box>      Game::boxes;
float Game::cameraX = 0.0f;
bool  Game::shiftPressed = false;
bool  Game::gameWorldReady = false;
int   Game::carriedBoxIndex = -1;
float Game::heavyPushTimer = 0.0f;
bool  Game::fatigueActive = false;
float Game::fatigueTimer = 0.0f;
int   Game::fatigueStep = 0;
int   Game::currentPushedBoxIndex = -1;
float Game::floorImpactCooldown = 0.0f;
float Game::questionMarkTimer = 0.0f;
int Game::tutorialWallIndex = -1;
float Game::creditsTimer = 0.0f;

bool            Game::gravityEnabled = false;
float           Game::cameraShakeTimer = 0.0f;
float           Game::cameraShakeIntensity = 0.0f;
GravitySeqState Game::gravitySeqState = GRAV_IDLE;
float           Game::gravitySeqTimer = 0.0f;

std::vector<FloatingHouse> Game::floatingHouses;
Texture Game::houseChicaTex;
Texture Game::houseMedianaTex;
Texture Game::houseGrandeTex;
Texture Game::treeTex;
Texture Game::questionMarkTex;
float   Game::treeX = 2500.0f;
float   Game::treeY = 0.0f;
float   Game::treeSize = 200.0f;

Apple   Game::apple = {};
Texture Game::appleTex;
Texture Game::appleGlowTex;

BackgroundLayer Game::cloudsBackLayer;
BackgroundLayer Game::mountainsLayer;
BackgroundLayer Game::cloudsForwardLayer;
BackgroundLayer Game::grassLayer;

float Game::musicFadeTimer = 0.0f;
bool  Game::musicFadeStarted = false;
bool Game::casasMusicStarted = false;
bool  Game::inHouse = false;
float Game::savedWorldX = 0.0f;
float Game::savedWorldY = 0.0f;
float Game::gravityNarrativeTimer = 0.0f;
int   Game::gravityNarrativeStage = 0;

void Game::resetWorld() {
    gameWorldReady = false;
}

// ============================================================
//  FloatingHouse::update
//  worldFloorTop : y superior del suelo del mundo (~105)
// ============================================================
void FloatingHouse::update(bool gravityOn, float dt, float worldFloorTop) {
    justLanded = false;
    floatTimer += dt * floatSpeed;

    if (!gravityOn || hasLanded) return;

    // Cada casa espera su fallDelay antes de empezar a caer
    if (fallDelayTimer < fallDelay) {
        fallDelayTimer += dt;
        return;
    }

    fallVelocity -= 0.55f;          // aceleracion por frame (igual que boxes)
    screenY += fallVelocity;

    // Piso de aterrizaje:
    //   pantalla  -> bottom of screen (y = height/2 + 5)
    //   mundo     -> floor real        (y = worldFloorTop + height/2)
    float landY = isWorldSpace ? (worldFloorTop + height / 2.0f)
        : (height / 2.0f + 5.0f);

    if (screenY <= landY) {
        screenY = landY;
        justLanded = !hasLanded;
        hasLanded = true;
        fallVelocity = 0.0f;
    }
}

// ============================================================
//  Helper para crear FloatingHouse con menos ruido
// ============================================================
static FloatingHouse makeHouse(float wx, float sy, float phase,
    float amp, float spd,
    float w, float h, int type,
    float pFactor, bool worldSpace,
    float delay) {
    FloatingHouse f;
    f.worldX = wx;  f.screenY = sy;
    f.floatTimer = phase; f.floatAmp = amp; f.floatSpeed = spd;
    f.width = w; f.height = h; f.spriteType = type;
    f.parallaxFactor = pFactor; f.isWorldSpace = worldSpace;
    f.isFalling = false;
    f.fallDelay = delay; f.fallDelayTimer = 0.0f;
    f.fallVelocity = 0.0f;
    f.hasLanded = false; f.justLanded = false;
    return f;
}

void Game::renderCredits()
{
    glClearColor(0.05f, 0.04f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    float t = creditsTimer;
    float alpha = std::min(t / 2.0f, 1.0f);

    // ---- Titulo ----

    glColor4f(1.0f, 0.9f, 0.3f, alpha);
    glRasterPos2f(232, 520);

    const char* title = "LEYES DE NEWTON";

    for (const char* c = title; *c; ++c)
        glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, *c);


    glColor4f(0.85f, 0.85f, 0.9f, alpha);
    glRasterPos2f(226, 494);

    const char* sub = "Un recorrido por la fisica clasica";

    for (const char* c = sub; *c; ++c)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);


    // ---- Las tres leyes ----

    if (t > 2.5f)
    {
        float a2 = std::min((t - 2.5f) / 1.5f, 1.0f);


        glColor4f(0.4f, 0.9f, 1.0f, a2);
        glRasterPos2f(82, 452);

        const char* l1 =
            "LEY I:   Un cuerpo en movimiento permanece en movimiento sin fuerza externa.";

        for (const char* c = l1; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);


        glColor4f(1.0f, 0.8f, 0.3f, a2);
        glRasterPos2f(82, 430);

        const char* l2 =
            "LEY II:  F = m x a   La fuerza es igual a la masa por la aceleracion.";

        for (const char* c = l2; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);


        glColor4f(0.9f, 0.5f, 1.0f, a2);
        glRasterPos2f(82, 408);

        const char* l3 =
            "LEY III: F12 = -F21  Toda accion tiene una reaccion igual y opuesta.";

        for (const char* c = l3; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }


    // ---- Separador ----

    if (t > 5.0f)
    {
        float a3 = std::min((t - 5.0f) / 1.5f, 1.0f);

        glDisable(GL_TEXTURE_2D);

        glColor4f(0.6f, 0.6f, 0.8f, a3 * 0.6f);
        glLineWidth(1.5f);

        glBegin(GL_LINES);
        glVertex2f(100, 370);
        glVertex2f(700, 370);
        glEnd();

        glLineWidth(1.0f);


        float y = 344.0f;
        float separacion = 28.0f;


        // ---- Musica ----

        glColor4f(0.75f, 0.85f, 1.0f, a3);
        glRasterPos2f(292, y);

        const char* mc = "Musica original:";

        for (const char* c = mc; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);


        y -= separacion;


        glColor4f(1.0f, 0.95f, 0.5f, a3);
        glRasterPos2f(178, y);

        const char* mn =
            "\"Mata Reyes Gael Alejandro  I.S.C.\"";

        for (const char* c = mn; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);


        y -= 45.0f;


        // ---- Tester ----

        glColor4f(0.75f, 0.85f, 1.0f, a3);
        glRasterPos2f(292, y);

        const char* m2 = "Tester:";

        for (const char* c = m2; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);


        y -= separacion;


        glColor4f(1.0f, 0.95f, 0.5f, a3);
        glRasterPos2f(178, y);

        const char* m3 =
            "Vega Hurtado Victor Manuel  I.S.C.";

        for (const char* c = m3; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }


    // ---- Isaac Newton quote ----

    if (t > 8.0f)
    {
        float a4 = std::min((t - 8.0f) / 1.5f, 1.0f);

        glColor4f(0.7f, 0.7f, 0.75f, a4);

        glRasterPos2f(128, 190);

        const char* q1 =
            "\"Si he visto mas lejos es porque estoy sentado sobre los hombros de gigantes.\"";

        for (const char* c = q1; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);


        glRasterPos2f(518, 168);

        const char* q2 = "— Isaac Newton";

        for (const char* c = q2; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }


    // ---- Instruccion de salida (pulsante) ----

    if (t > 10.0f)
    {
        float pulse = 0.6f + 0.4f * std::sin(t * 2.5f);

        glColor4f(0.8f, 0.8f, 0.8f, pulse);
        glRasterPos2f(274, 80);

        const char* ret =
            "Presiona ESPACIO para volver al inicio";

        for (const char* c = ret; *c; ++c)
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }
}

// ============================================================
//  init
// ============================================================
void Game::init() {
    glClearColor(0.53f, 0.81f, 0.98f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluOrtho2D(0, 800, 0, 600);
    AudioManager::init();
    AudioManager::startWind();
    AudioManager::playMusic();
    SceneManager::setScene(SCENE_TITLE);
    TitleScreen::init();
}

// ============================================================
//  update
// ============================================================
void Game::update(int value) {
    const float dt = 0.016f;

    // ============================================================
    //  Gestor de transicion de escenas — corre CADA FRAME antes de todo
    // ============================================================
    static GameScene prevScene = SCENE_TITLE;
    GameScene currentScene = SceneManager::currentScene;

    // Entrar a SCENE_MAP desde cualquier otra escena
    if (currentScene == SCENE_MAP && prevScene != SCENE_MAP) {
        HouseScreen::init();      // siempre re-init al entrar
        gameWorldReady = false;   // las zonas necesitaran re-init al salir
    }

    // Salir de SCENE_MAP hacia cualquier otra escena
    if (prevScene == SCENE_MAP && currentScene != SCENE_MAP) {
        AudioManager::stopChimenea();
        AudioManager::stopPasosMadera();

        if (player) {
            // Soltar caja si llevaba algo
            if (player->isCarrying && carriedBoxIndex >= 0
                && carriedBoxIndex < (int)boxes.size()) {
                boxes[carriedBoxIndex].isBeingCarried = false;
                boxes[carriedBoxIndex].velocityX = 0.0f;
                boxes[carriedBoxIndex].velocityY = 0.0f;
                const float FLOOR_TOP = grassLayer.y + grassLayer.height;
                boxes[carriedBoxIndex].y = FLOOR_TOP + boxes[carriedBoxIndex].height / 2.0f;
                boxes[carriedBoxIndex].x = savedWorldX + 60.0f;
            }
            player->isCarrying = false;
            carriedBoxIndex = -1;
            player->pickupEffectActive = false;
            player->currentHeadState = Player::HEAD_IDLE;
            fatigueActive = false;
            fatigueTimer = 0.0f;
            fatigueStep = 0;
            heavyPushTimer = 0.0f;

            // Restaurar posicion del mundo
            // Restaurar posicion y mundo segun la escena destino
            if (currentScene == SCENE_TUTORIAL) {
                player->x = (savedWorldX > 100.0f) ? savedWorldX : 1850.0f;
                player->y = (savedWorldY > 50.0f) ? savedWorldY : 130.0f;
                player->velocityX = 0.0f;
                player->velocityY = 0.0f;
                restoreTutorialWorld();   // <- restaura fondos + cajas del tutorial
                gameWorldReady = true;    // no llama initGameWorld ni TutorialOverlay::init
                if (gravitySeqState == GRAV_POST) AudioManager::playCasasMusic();
                else                              AudioManager::playMusic();
            }
        }
        inHouse = false;
    }

    // Al entrar a una ZONA desde la CASA: asegurar re-init
    if (prevScene == SCENE_MAP && (currentScene == SCENE_ZONE1
        || currentScene == SCENE_ZONE2 || currentScene == SCENE_ZONE3)) {
        gameWorldReady = false;
    }

    prevScene = currentScene;

    // Shake countdown (independiente de escena)
    if (cameraShakeTimer > 0.0f) {
        cameraShakeTimer -= dt;
        if (cameraShakeTimer < 0.0f) cameraShakeTimer = 0.0f;
    }


    switch (SceneManager::currentScene) {
    case SCENE_TITLE:
        TitleScreen::update(dt);
        break;
    case SCENE_TUTORIAL:
        if (!gameWorldReady) {
            initGameWorld();
            TutorialOverlay::init();
            gameWorldReady = true;
        }
        updateGameWorld();
        if (player)
            TutorialOverlay::update(dt, player->isOnGround, player->isCarrying);
        break;
    case SCENE_MAP:
    {
        if (player) {
            const float HOUSE_FLOOR_Y = 140.0f;  // <- ajusta si Newton sigue flotando

            // Movimiento horizontal
            player->velocityX += player->accelerationX;
            if (player->velocityX > player->maxSpeed) player->velocityX = player->maxSpeed;
            if (player->velocityX < -player->maxSpeed) player->velocityX = -player->maxSpeed;
            player->velocityX *= player->friction;
            if (std::abs(player->velocityX) < 0.05f) player->velocityX = 0.0f;
            player->x += player->velocityX;

            // Limites de la habitacion
            if (player->x < 80.0f) player->x = 80.0f;
            if (player->x > 720.0f) player->x = 720.0f;

            // Anclaje al suelo de la casa
            player->y = HOUSE_FLOOR_Y;
            player->isOnGround = true;

            // Direccion
            if (player->velocityX > 0.2f) player->facingRight = true;
            else if (player->velocityX < -0.2f) player->facingRight = false;

            // Estado y animacion
            if (std::abs(player->velocityX) > 0.2f) {
                player->currentState = RUN;
                player->idleTimer = 0.0f;
                player->headOffsetY = 45.0f;
                player->bodyOffsetY = 0.0f;
                player->bodyRotation = player->velocityX * 1.5f;
                player->headRotation = player->velocityX * 0.4f;
                player->animationTimer += std::abs(player->velocityX) * 0.015f;
                if (player->animationTimer >= 1.0f) {
                    if (++player->currentRunFrame > 3) player->currentRunFrame = 0;
                    player->animationTimer = 0.0f;
                }
            }
            else {
                player->currentState = IDLE;
                player->idleTimer += 0.05f;
                player->headOffsetY = 45.0f + std::sin(player->idleTimer) * 2.5f;
                player->bodyOffsetY = std::sin(player->idleTimer) * 1.0f;
                player->bodyRotation *= 0.8f;
                player->headRotation *= 0.8f;
            }
            player->collisionTopOffset = player->headOffsetY + 35.0f;

            // Pasos de madera — suenan al caminar dentro de la casa
            if (std::abs(player->velocityX) > 0.3f) {
                if (!AudioManager::isPasosMaderaPlaying()) AudioManager::startPasosMadera();
            }
            else {
                if (AudioManager::isPasosMaderaPlaying()) AudioManager::stopPasosMadera();
            }

            // Sincronizar posicion con HouseScreen para detectar puertas cercanas
            HouseScreen::newtonX = player->x;
            HouseScreen::update(dt);
        }
    }
    break;
    case SCENE_ZONE1:
        if (!gameWorldReady) {
            initZone1();
            gameWorldReady = true;
        }
        updateGameWorld();
        Zone1::update(dt, player, platforms, boxes);
        break;
    case SCENE_ZONE2:
        if (!gameWorldReady) { initZone2(); gameWorldReady = true; }
        updateGameWorld();
        Zone2::update(dt, player, platforms, boxes);
        break;
    case SCENE_ZONE3:
        if (!gameWorldReady) { initZone3(); gameWorldReady = true; }
        updateGameWorld();
        Zone3::update(dt, player, platforms, boxes);
        break;
    case SCENE_CREDITS:
        creditsTimer += 0.016f;
        break;
    }

    AudioManager::update();
    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

// ============================================================
//  render
// ============================================================
void Game::render() {
    // AGREGAR ESTE BLOQUE AL INICIO, ANTES DE TODO LO DEMÁS:
    switch (SceneManager::currentScene) {
    case SCENE_TITLE:
    case SCENE_TUTORIAL:
    case SCENE_MAP:
        glClearColor(0.53f, 0.81f, 0.98f, 1.0f); break;  // azul cielo
    case SCENE_ZONE1:
        glClearColor(0.68f, 0.82f, 0.92f, 1.0f); break;  // cielo nieve
    case SCENE_ZONE2:
        glClearColor(0.45f, 0.70f, 0.92f, 1.0f); break;  // tarde verano
    case SCENE_ZONE3:
        glClearColor(0.08f, 0.06f, 0.14f, 1.0f); break;  // laboratorio
    case SCENE_CREDITS:
        glClearColor(0.05f, 0.04f, 0.12f, 1.0f); break;  // creditos
    default:
        glClearColor(0.53f, 0.81f, 0.98f, 1.0f); break;
    }

    if (SceneManager::currentScene == SCENE_TITLE) {
        TitleScreen::render();
        return;
    }
    glClear(GL_COLOR_BUFFER_BIT);
    switch (SceneManager::currentScene) {
    case SCENE_TUTORIAL:
        renderGameWorld();
        if (gravitySeqState == GRAV_IDLE) {
            TutorialOverlay::render();
        }
        break;
    case SCENE_MAP:
        HouseScreen::render();
        if (player) {
            glMatrixMode(GL_MODELVIEW);
            glLoadIdentity();   // coordenadas de pantalla, sin camara del mundo
            player->render();   // player->x/y ya son las de la casa
        }
        break;
    case SCENE_ZONE1:
        renderGameWorld();
        Zone1::render(cameraX, player, boxes);
        break;
    case SCENE_ZONE2:
    {
        // Orden de capas: cielo → nubes → casa → trigo trasero →
        //                 plataformas/cajas/Newton → trigo frontal + UI
        Zone2::bgSky.render(cameraX);
        cloudsBackLayer.render(cameraX);          // nubes reutilizadas del tutorial
        Zone2::bgCasa.render(cameraX);            // casa/granero estatico
        Zone2::bgTrigoTrasero.render(cameraX);    // trigo de fondo

        // Objetos del mundo
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslatef(-cameraX, 0, 0);
        for (auto& p : platforms) p.render();
        for (int i = 0; i < (int)boxes.size(); i++) {
            if (i == Zone2::CART_INDEX)    continue;   // sprite propio
            if (boxes[i].x < -9000.0f)    continue;   // heno absorbido (fuera del mundo)
            boxes[i].render();
        }
        if (player) player->render();             // Newton visible

        // Zone2::render dibuja: trigo frontal ENCIMA de Newton → carreta → UI
        Zone2::render(cameraX, player, boxes);
    }
    break;
    case SCENE_ZONE3:
    {
        Zone3::bgLab.render(cameraX);
        glMatrixMode(GL_MODELVIEW); glLoadIdentity();
        glTranslatef(-cameraX, 0, 0);
        for (auto& p : platforms) p.render();
        for (auto& b : boxes) b.render();
        if (player) player->render();
        Zone3::render(cameraX, player, boxes);
    }
    break;
    case SCENE_CREDITS:
        renderCredits();
        break;
    default: break;
    }
    glutSwapBuffers();
}

// ============================================================
//  triggerGravityEvent  (sustituye a enableGravity)
//  Inicia la secuencia:
//    SURPRISED (1.5s) -> SHAKE (0.8s) -> FALL (5s) -> POST
// ============================================================
void Game::triggerGravityEvent() {
    if (gravitySeqState != GRAV_IDLE) return;   // ya en progreso
    gravitySeqState = GRAV_SURPRISED;
    gravitySeqTimer = 0.0f;

    // Newton sorprendido durante la pausa
    questionMarkTimer = 1.5f;

    // Silencio total
    AudioManager::stopAllSounds();
}

// ============================================================
//  keyDown
// ============================================================
void Game::keyDown(unsigned char key, int x, int y) {
    switch (SceneManager::currentScene) {

    case SCENE_TITLE:
        TitleScreen::keyDown(key);
        break;

    case SCENE_TUTORIAL:
        switch (key) {
        case 'a': case 'A': player->moveLeft();  break;
        case 'd': case 'D': player->moveRight(); break;
        case ' ':
            if (gravityEnabled) player->jump();
            else                player->noGravitySpaceTimer = 0.5f;
            break;
        case 'e': case 'E': handlePickupDrop(); break;
        }
        TutorialOverlay::onKeyDown(key, shiftPressed);
        break;

    case SCENE_MAP:
        switch (key) {
        case 'a': case 'A': player->moveLeft();  break;
        case 'd': case 'D': player->moveRight(); break;
        case 'e': case 'E': HouseScreen::onInteract(); break;
        }
        break;                       // ← este cierra el case SCENE_MAP

    case SCENE_ZONE1:
        switch (key) {
        case 'a': case 'A': player->moveLeft();        break;
        case 'd': case 'D': player->moveRight();       break;
        case ' ':            player->jump();            break;
        case 'e': case 'E':  handlePickupDrop();       break;
        case 'g': case 'G':
        case 'c': case 'C':  Zone1::onKeyDown(key);   break;
        }
        break;

    case SCENE_ZONE2:
        switch (key) {
        case 'a': case 'A': player->moveLeft();  break;
        case 'd': case 'D': player->moveRight(); break;
        case ' ':            player->jump();     break;
        case 'e': case 'E':  handlePickupDrop(); break;
        }
        break;

    case SCENE_ZONE3:
        switch (key) {
        case 'a': case 'A': if (!Zone3::newtonOnCart) player->moveLeft();  break;
        case 'd': case 'D': if (!Zone3::newtonOnCart) player->moveRight(); break;
        case ' ':            if (!Zone3::newtonOnCart) player->jump();      break;
        case 'e': case 'E':  handlePickupDrop(); break;
        }
        break;
    case SCENE_CREDITS:
        // Solo permitir salir despues de que termine la secuencia (10 segundos)
        if (key == ' ' && creditsTimer >= 10.0f) {
            creditsTimer = 0.0f;
            resetWorld();   // <- fuerza re-init de todo al volver
            SceneManager::setScene(SCENE_TITLE);
        }
        break;

    default: break;
    }
}

void Game::keyUp(unsigned char key, int x, int y) {
    switch (SceneManager::currentScene) {
    case SCENE_MAP:
        switch (key) {
        case 'a': case 'A': case 'd': case 'D': player->stop(); break;
        }
        break;
    case SCENE_TUTORIAL:
    case SCENE_ZONE1: case SCENE_ZONE2: case SCENE_ZONE3:
        switch (key) {
        case 'a': case 'A': case 'd': case 'D': player->stop(); break;
        }
        break;
    default: break;
    }
}

void Game::mouseClick(int button, int state, int x, int y) {
    if (SceneManager::currentScene == SCENE_TITLE)
        TitleScreen::mouseClick(button, state, x, y);
}
void Game::mouseMove(int x, int y) { (void)x; (void)y; }
void Game::specialKeyDown(int key, int x, int y) {
    if (key == GLUT_KEY_SHIFT_L || key == GLUT_KEY_SHIFT_R) shiftPressed = true;
}
void Game::specialKeyUp(int key, int x, int y) {
    if (key == GLUT_KEY_SHIFT_L || key == GLUT_KEY_SHIFT_R) shiftPressed = false;
}

// ============================================================
//  initGameWorld
// ============================================================
void Game::initGameWorld() {

    // --- Fondos parallax ---
    cloudsBackLayer.texture.load("assets/bg_clouds_back.png");
    cloudsBackLayer.scrollSpeed = 0.02f;
    cloudsBackLayer.y = 0; cloudsBackLayer.width = 800; cloudsBackLayer.height = 600;

    mountainsLayer.texture.load("assets/bg_mountains.png");
    mountainsLayer.scrollSpeed = 0.15f;
    mountainsLayer.y = 0; mountainsLayer.width = 800; mountainsLayer.height = 600;

    cloudsForwardLayer.texture.load("assets/bg_clouds_front.png");
    cloudsForwardLayer.scrollSpeed = 0.35f;
    cloudsForwardLayer.y = 300; cloudsForwardLayer.width = 800; cloudsForwardLayer.height = 300;

    grassLayer.texture.load("assets/bg_grass.png");
    grassLayer.scrollSpeed = 1.0f;
    grassLayer.y = -75; grassLayer.width = 800; grassLayer.height = 180;

    // --- Texturas opcionales (no crashean si el archivo no existe) ---
    houseChicaTex.load("assets/casa_chica.png");
    houseMedianaTex.load("assets/casa_mediana.png");
    houseGrandeTex.load("assets/casa_grande.png");
    treeTex.load("assets/arbol.png");
    appleTex.load("assets/manzana.png");
    appleGlowTex.load("assets/glow.png");
    questionMarkTex.load("assets/question_mark.png"); // sprite opcional

    HouseScreen::loadTextures();   // <- agregar aqui

    // --- Constante de suelo ---
    //   grassLayer.y + grassLayer.height = -75 + 180 = 105
    const float FLOOR_TOP = grassLayer.y + grassLayer.height;   // 105
    const float FLOOR_CENTERY = FLOOR_TOP - 10.0f;               // 95

    // --- Arbol (mucho mas lejos y mas grande que Newton) ---
    //   treeSize=200 => 4x el ancho de Newton (50). Ocupa 200x200 unidades de mundo.
    treeX = 2500.0f;           // lejos del spawn para incentivar explorar
    treeSize = 450.0f;            // <- ajusta aqui si lo quieres mas grande
    treeY = FLOOR_TOP + treeSize / 2.2f;  // base del arbol en el suelo (= 205)

    // --- Manzana ---
    //   Inicia oculta; al completar tutorial pasa a APPLE_ON_TREE.
    //   Cuando Newton se acerca (~400 unidades del arbol) cae al suelo.
    apple = {};
    apple.width = 30.0f;
    apple.height = 30.0f;
    apple.x = treeX;
    apple.y = FLOOR_TOP + treeSize * 0.80f;  // 80% de la altura del arbol
    apple.state = APPLE_HIDDEN;

    // --- Jugador ---
    if (player) { delete player; player = nullptr; }
    player = new Player(200, FLOOR_TOP + 25.0f);

    // --- Plataformas ---
    platforms.clear();
    // Suelo principal: 8000 unidades de ancho, centrado en x=4000
    platforms.push_back(Platform(4000, FLOOR_CENTERY, 8000, 20.0f, false));
    // Pared izquierda invisible: evita que el jugador se salga por la izquierda
    platforms.push_back(Platform(-10, 300, 20, 600, false));
    // Pared derecha del mundo tutorial (mas alla del arbol)
    platforms.push_back(Platform(3300, 300, 20, 600, false));
    tutorialWallIndex = (int)platforms.size();
    platforms.push_back(Platform(830, 300, 20, 600, false));


    // --- Cajas del tutorial (proximas al spawn) ---
    boxes.clear();
    boxes.push_back(Box(450, FLOOR_TOP + 25.0f, 50, 50, 2.0f, true));   // ligera
    boxes.push_back(Box(650, FLOOR_TOP + 35.0f, 70, 70, 10.0f, true));   // pesada
    // La caja fija esta comentada; descomenta si quieres un objeto inmovible
    // boxes.push_back(Box(850, FLOOR_TOP + 45.0f, 90, 90, 0.0f, false));

    // --- Casas flotantes ---
    //
    //  CAPAS DE PROFUNDIDAD:
    //    Chica   (fondo lejano) : parallaxFactor=0.07  -> casi no se mueven
    //    Mediana (fondo medio)  : parallaxFactor=0.18  -> algo de parallax
    //    Grande  (mundo real)   : parallaxFactor=1.0, isWorldSpace=true
    //                             -> sigue la camara como un objeto del mundo
    //                             -> cae al suelo REAL cuando se activa la gravedad
    //
    //   makeHouse(worldX, screenY, phase, amp, spd, w, h, type, pFactor, worldSpace, fallDelay)
    //
    floatingHouses.clear();

    // -- Chicas (fondo lejano, parallaxFactor=0.30, 55x55) --
    // Estándar (55x55) — alturas normales ~460-475
    floatingHouses.push_back(makeHouse(1000, 465, 0.0f, 3.2f, 0.60f, 55, 55, 0, 0.30f, false, 0.0f));
    floatingHouses.push_back(makeHouse(1350, 472, 1.2f, 3.8f, 0.55f, 55, 55, 0, 0.30f, false, 2.5f));
    floatingHouses.push_back(makeHouse(1750, 460, 2.8f, 3.5f, 0.65f, 55, 55, 0, 0.30f, false, 5.0f));

    // Pequeñas (40x40) — más abajo ~430-445, dan sensación de mayor distancia
    floatingHouses.push_back(makeHouse(1120, 438, 0.7f, 2.5f, 0.45f, 40, 40, 0, 0.30f, false, 1.5f));
    floatingHouses.push_back(makeHouse(1520, 432, 1.9f, 2.8f, 0.50f, 40, 40, 0, 0.30f, false, 4.0f));
    floatingHouses.push_back(makeHouse(1920, 442, 0.3f, 2.6f, 0.55f, 40, 40, 0, 0.30f, false, 6.5f));

    // Muy pequeñas (26x26) — casi en el horizonte ~405-420
    floatingHouses.push_back(makeHouse(1200, 412, 1.4f, 1.8f, 0.38f, 26, 26, 0, 0.30f, false, 3.0f));
    floatingHouses.push_back(makeHouse(1650, 408, 2.5f, 1.6f, 0.35f, 26, 26, 0, 0.30f, false, 5.8f));
    floatingHouses.push_back(makeHouse(2100, 418, 0.9f, 2.0f, 0.40f, 26, 26, 0, 0.30f, false, 7.0f));

    // ---- MEDIANAS (parallaxFactor=0.50) ----

    // Estándar (95x80) — alturas normales ~485-500
    floatingHouses.push_back(makeHouse(950, 494, 0.5f, 5.0f, 0.45f, 95, 80, 1, 0.50f, false, 0.8f));
    floatingHouses.push_back(makeHouse(1300, 488, 2.1f, 4.5f, 0.50f, 95, 80, 1, 0.50f, false, 3.2f));
    floatingHouses.push_back(makeHouse(1620, 502, 3.5f, 5.5f, 0.55f, 95, 80, 1, 0.50f, false, 6.0f));

    // Más pequeñas (68x58) — algo más bajas ~462-475
    floatingHouses.push_back(makeHouse(1080, 468, 1.0f, 4.0f, 0.48f, 68, 58, 1, 0.50f, false, 1.8f));
    floatingHouses.push_back(makeHouse(1460, 464, 2.7f, 3.8f, 0.52f, 68, 58, 1, 0.50f, false, 4.5f));
    floatingHouses.push_back(makeHouse(1850, 476, 0.8f, 4.2f, 0.46f, 68, 58, 1, 0.50f, false, 6.8f));

    // Aún más pequeñas (50x44) — casi al nivel de las chicas ~448-455
    floatingHouses.push_back(makeHouse(1180, 452, 1.6f, 3.5f, 0.42f, 50, 44, 1, 0.50f, false, 2.2f));
    floatingHouses.push_back(makeHouse(1720, 448, 3.2f, 3.2f, 0.44f, 50, 44, 1, 0.50f, false, 5.5f));

    // -- Grande (espacio de mundo, cae al suelo real) --
    floatingHouses.push_back(makeHouse(1800, 460, 1.0f, 6.0f, 0.35f, 300, 280, 2, 1.0f, true, 0.9f));

    // --- Estado de gravedad ---
    gravityEnabled = false;
    gravitySeqState = GRAV_IDLE;
    gravitySeqTimer = 0.0f;
    cameraShakeTimer = 0.0f;
    cameraShakeIntensity = 0.0f;
    questionMarkTimer = 0.0f;
    floorImpactCooldown = 0.0f;

    // --- Estado de fade de musica ---
    musicFadeTimer = 0.0f;
    musicFadeStarted = false;

    // --- Indices de carga ---
    carriedBoxIndex = -1;
    heavyPushTimer = 0;
    fatigueActive = false;
    fatigueTimer = 0;
    fatigueStep = 0;
    currentPushedBoxIndex = -1;
    inHouse = false;
}

// ============================================================
//  restoreTutorialWorld
//  Solo restaura fondos, plataformas y cajas del tutorial.
//  NO resetea gravedad, overlay ni posicion del jugador.
// ============================================================
void Game::restoreTutorialWorld() {
    // Fondos del tutorial
    glClearColor(0.53f, 0.81f, 0.98f, 1.0f);
    cloudsBackLayer.texture.load("assets/bg_clouds_back.png");
    cloudsBackLayer.scrollSpeed = 0.02f;
    cloudsBackLayer.y = 0; cloudsBackLayer.width = 800; cloudsBackLayer.height = 600;

    mountainsLayer.texture.load("assets/bg_mountains.png");
    mountainsLayer.scrollSpeed = 0.15f;
    mountainsLayer.y = 0; mountainsLayer.width = 800; mountainsLayer.height = 600;

    cloudsForwardLayer.texture.load("assets/bg_clouds_front.png");
    cloudsForwardLayer.scrollSpeed = 0.35f;
    cloudsForwardLayer.y = 300; cloudsForwardLayer.width = 800; cloudsForwardLayer.height = 300;

    grassLayer.texture.load("assets/bg_grass.png");
    grassLayer.scrollSpeed = 1.0f;
    grassLayer.y = -75; grassLayer.width = 800; grassLayer.height = 180;

    // Restaurar plataformas y cajas del tutorial
    const float FLOOR_TOP = grassLayer.y + grassLayer.height;   // 105
    const float FLOOR_CENTERY = FLOOR_TOP - 10.0f;                 // 95
    platforms.clear();
    platforms.push_back(Platform(4000, FLOOR_CENTERY, 8000, 20.0f, false));
    platforms.push_back(Platform(-10, 300, 20, 600, false));
    platforms.push_back(Platform(3300, 300, 20, 600, false));
    tutorialWallIndex = -1;   // la pared ya fue eliminada cuando se completo el tutorial

    boxes.clear();
    boxes.push_back(Box(450, FLOOR_TOP + 25.0f, 50, 50, 2.0f, true));
    boxes.push_back(Box(650, FLOOR_TOP + 35.0f, 70, 70, 10.0f, true));

    bool hasWorldSpaceHouse = false;
    for (auto& h : floatingHouses) {
        if (h.isWorldSpace) { hasWorldSpaceHouse = true; break; }
    }

    if (!hasWorldSpaceHouse) {
        FloatingHouse bigHouse = {};
        bigHouse.worldX = 1800.0f;
        // screenY = suelo + mitad de la altura de la casa
        bigHouse.screenY = 105.0f + 140.0f;   // FLOOR_TOP + height/2
        bigHouse.width = 300.0f;
        bigHouse.height = 280.0f;
        bigHouse.spriteType = 2;         // houseGrandeTex
        bigHouse.parallaxFactor = 1.0f;
        bigHouse.isWorldSpace = true;
        bigHouse.isFalling = false;
        bigHouse.hasLanded = true;      // ya aterrizó, no cae de nuevo
        bigHouse.floatAmp = 0.0f;      // sin flotamiento post-aterrizaje
        bigHouse.floatSpeed = 0.0f;
        bigHouse.floatTimer = 0.0f;
        bigHouse.fallDelay = 0.0f;
        bigHouse.fallDelayTimer = 0.0f;
        bigHouse.fallVelocity = 0.0f;
        bigHouse.justLanded = false;
        floatingHouses.push_back(bigHouse);
    }

    cameraX = std::max(0.0f, savedWorldX - 400.0f);
    carriedBoxIndex = -1;
    // Restaurar musica segun estado
    if (gravitySeqState == GRAV_POST && casasMusicStarted) {
        AudioManager::playCasasMusic();   // retomar el loop de casas
    }
    else if (gravitySeqState != GRAV_POST) {
        AudioManager::playMusic();
    }
}

void Game::initZone1() {
    // Cielo azul-nieve
    glClearColor(0.68f, 0.82f, 0.92f, 1.0f);  // <- color en lugar de negro

    // Fondos de nieve
    cloudsBackLayer.texture.load("assets/montañas_nieve.png");
    cloudsBackLayer.scrollSpeed = 0.08f;
    cloudsBackLayer.y = 120; cloudsBackLayer.width = 800; cloudsBackLayer.height = 500;

    mountainsLayer.texture.load("assets/arboles_nieve.png");  // delante de montañas
    mountainsLayer.scrollSpeed = 0.20f;
    mountainsLayer.y = 150; mountainsLayer.width = 800; mountainsLayer.height = 250;

    cloudsForwardLayer.texture.load("assets/suelo_nieve_zona1.png");
    cloudsForwardLayer.scrollSpeed = 0.60f;
    cloudsForwardLayer.y = 0; cloudsForwardLayer.width = 800; cloudsForwardLayer.height = 250;

    grassLayer.texture.load("assets/hielo_zona1.png");
    grassLayer.scrollSpeed = 1.0f;
    grassLayer.y = -75; grassLayer.width = 800; grassLayer.height = 200;

    // Jugador
    const float FLOOR_TOP = 105.0f;
    if (player) { delete player; player = nullptr; }
    player = new Player(200, FLOOR_TOP + 25.0f);

    // Plataformas y cajas — Zone1 las llena
    Zone1::init(platforms, boxes);
    Zone1::eqStage = EQ_NONE;
    Zone1::eqTimer = 0.0f;

    // Estado comun
    cameraX = 0.0f;
    gravityEnabled = true;
    carriedBoxIndex = -1;
    heavyPushTimer = 0; fatigueActive = false;
    fatigueTimer = 0; fatigueStep = 0;
    currentPushedBoxIndex = -1;
    floorImpactCooldown = 0.0f;
    inHouse = false;

    floatingHouses.clear();
}

void Game::initZone2() {
    // Cielo azul claro tipo tarde de verano
    glClearColor(0.45f, 0.70f, 0.92f, 1.0f);

    // Reutilizar cloudsBackLayer con las nubes del tutorial
    cloudsBackLayer.texture.load("assets/bg_clouds_back.png");
    cloudsBackLayer.scrollSpeed = 0.05f;
    cloudsBackLayer.y = 200.0f; cloudsBackLayer.width = 800.0f; cloudsBackLayer.height = 400.0f;

    if (player) { delete player; player = nullptr; }
    const float FLOOR_TOP = 105.0f;
    player = new Player(200, FLOOR_TOP + 25.0f);

    Zone2::init(platforms, boxes);   // fondos de Zone2 se cargan aqui

    cameraX = 0.0f;
    gravityEnabled = true;
    carriedBoxIndex = -1;
    heavyPushTimer = 0; fatigueActive = false;
    fatigueTimer = 0; fatigueStep = 0;
    currentPushedBoxIndex = -1;
    inHouse = false;
}

void Game::initZone3() {
    glClearColor(0.08f, 0.06f, 0.14f, 1.0f);   // laboratorio nocturno, casi negro

    if (player) { delete player; player = nullptr; }
    const float FLOOR_TOP = 105.0f;
    player = new Player(200, FLOOR_TOP + 25.0f);

    Zone3::init(platforms, boxes);

    cameraX = 0.0f;
    gravityEnabled = true;
    carriedBoxIndex = -1;
    heavyPushTimer = 0; fatigueActive = false;
    fatigueTimer = 0; fatigueStep = 0;
    currentPushedBoxIndex = -1;
    inHouse = false;
    floatingHouses.clear();
}
// ============================================================
//  updateGameWorld
// ============================================================
void Game::updateGameWorld() {
    if (player == nullptr) { initGameWorld(); gameWorldReady = true; }
    const float dt = 0.016f;
    const float FLOOR_TOP = grassLayer.y + grassLayer.height;   // ~105

    if (SceneManager::currentScene == SCENE_ZONE1) {
        static bool prevIce = true;
        if (prevIce != Zone1::iceFloor) {
            prevIce = Zone1::iceFloor;
            grassLayer.texture.load(Zone1::iceFloor
                ? "assets/hielo_zona1.png"
                : "");
        }
    }

    // Eliminar pared derecha del tutorial al completar
    if (TutorialOverlay::isCompleted() && tutorialWallIndex >= 0) {
        platforms[tutorialWallIndex].x = -5000.0f;  // mueve fuera del mundo
        tutorialWallIndex = -1;
    }

    // ---- Sprint (bloqueado mientras carga) ----
    if (shiftPressed && !player->isCarrying) player->startSprint();
    else                                     player->stopSprint();

    // ---- Fisica del jugador ----
    player->update(platforms);

    // ---- Fisica de cajas ----
    for (auto& box : boxes) box.update(platforms, gravityEnabled);

    // Sonido de aterrizaje de cajas
    for (auto& box : boxes) {
        if (box.justLanded) {
            AudioManager::playBoxLand();
            box.justLanded = false;
        }
    }

    // ---- Posicion de carry (gana sobre fisica) ----
    if (player->isCarrying && carriedBoxIndex >= 0) {
        Box& cbox = boxes[carriedBoxIndex];
        const float CARRY_CLEARANCE = -15.0f;  // <- ajusta para subir/bajar la caja
        float headTopY = player->headOffsetY + 35.0f;
        cbox.x = player->x;
        cbox.y = player->y + headTopY + cbox.height / 2.0f + CARRY_CLEARANCE;
        cbox.velocityX = 0.0f;
        cbox.velocityY = 0.0f;
    }

    currentPushedBoxIndex = -1;
    resolvePlayerBoxCollisions();
    resolveBoxBoxCollisions();
    updateFatigueSystem(dt);

    // ---- questionMark timer (Newton sorprendido) ----
    if (questionMarkTimer > 0.0f) {
        questionMarkTimer -= dt;
        if (questionMarkTimer < 0.0f) questionMarkTimer = 0.0f;
        // Forzar cara sorprendida mientras dure el timer
        if (!player->fatigueOverride && !player->isCarrying)
            player->currentHeadState = Player::HEAD_SURPRISED;
    }

    // ---- Manzana ----
    // Aparece al completar tutorial
    if (SceneManager::currentScene == SCENE_TUTORIAL) {
        if (apple.state == APPLE_HIDDEN && TutorialOverlay::isCompleted())
            apple.state = APPLE_ON_TREE;
        updateApple(dt);
    }

    // ---- Casas flotantes ----
    updateHouses(dt);

    // ---- Secuencia dramatica de gravedad ----
    switch (gravitySeqState) {

    case GRAV_SURPRISED:
        // Pausa dramatica de 1.5 s — Newton esta en shock
        gravitySeqTimer += dt;
        if (gravitySeqTimer >= 1.5f) {
            gravitySeqState = GRAV_SHAKE;
            gravitySeqTimer = 0.0f;
            cameraShakeTimer = 0.8f;
            cameraShakeIntensity = 3.5f;
            AudioManager::playTemblor();
        }
        break;

    case GRAV_SHAKE:
        gravitySeqTimer += dt;
        if (gravitySeqTimer >= 2.0f) {
            gravitySeqState = GRAV_FALL;
            gravitySeqTimer = 0.0f;
            gravityEnabled = true;
            for (auto& h : floatingHouses) h.isFalling = true;
            AudioManager::playSuspenso();

            // Shake de 11 s exactos (duración del temblor) con componente Y
            cameraShakeTimer = 20.0f;
            cameraShakeIntensity = 4.5f;
        }
        break;

    case GRAV_FALL:
        gravitySeqTimer += dt;
        AudioManager::updateSuspenso(dt);
        if (gravitySeqTimer >= 9.0f) {
            gravitySeqState = GRAV_POST;
            gravitySeqTimer = 0.0f;
            // =======================================================
            // TODO: aqui empieza la nueva musica de fondo post-evento
            // Descomenta y ajusta cuando tengas el archivo:
            // AudioManager::playPostGravityMusic();
            // =======================================================
        }
        break;

    case GRAV_POST:
        gravityNarrativeTimer += dt;
        {
            int stage = (int)(gravityNarrativeTimer / 4.0f);
            if (stage != gravityNarrativeStage) gravityNarrativeStage = stage;
        }
        // Arrancar casas.mp3 al terminar la narrativa (20 segundos)
        if (gravityNarrativeStage >= 5 && !casasMusicStarted) {
            casasMusicStarted = true;
            AudioManager::stopMusic();          // detener musica previa
            AudioManager::playCasasMusic();     // loop de casas desde aqui
        }
        break;

    default: break;
    }

    // ---- Shake countdown (tambien corre fuera de GRAV_SHAKE) ----
    if (cameraShakeTimer > 0.0f) {
        cameraShakeTimer -= dt;
        if (cameraShakeTimer < 0.0f) cameraShakeTimer = 0.0f;
    }

    if (!casasMusicStarted && TutorialOverlay::isCompleted() && gravitySeqState == GRAV_IDLE) {
        casasMusicStarted = true;
        AudioManager::playCasasMusic();
    }

    // ---- Fade-out de musica al completar tutorial ----
    if (TutorialOverlay::isCompleted() && !musicFadeStarted
        && gravitySeqState == GRAV_IDLE)
    {
        musicFadeStarted = true;
        musicFadeTimer = 0.0f;
    }
    if (musicFadeStarted && musicFadeTimer < 2.0f
        && gravitySeqState == GRAV_IDLE)
    {
        musicFadeTimer += dt;
        float vol = AudioManager::musicVolume * (1.0f - musicFadeTimer / 2.0f);
        if (vol < 0.0f) vol = 0.0f;
        AudioManager::setMusicVolume(vol);

        if (musicFadeTimer >= 2.0f) {
            AudioManager::stopMusic();
            // =======================================================
            // TODO: aqui empieza musica_suspenso (ambiental atmosferica)
            //   mientras el jugador explora hacia el arbol.
            // Descomenta y ajusta cuando tengas el archivo:
            //   AudioManager::playSuspenseBgMusic();
            // =======================================================
        }
    }

    // ---- Audio de pasos ----
    bool actuallyMoving = std::abs(player->velocityX) > 0.3f;
    bool inMovingState = (player->currentState == RUN ||
        player->currentState == PUSH ||
        player->currentState == CARRY);
    if (actuallyMoving && inMovingState) {
        if (!AudioManager::isWalkPlaying()) AudioManager::startWalking();
        AudioManager::updateWalkPitch(std::abs(player->velocityX), player->walkSpeed);
    }
    else {
        if (AudioManager::isWalkPlaying()) AudioManager::stopWalking();
    }

    static bool prevJump = false;
    if (player->jumpStarted && !prevJump) AudioManager::playJump();
    prevJump = player->jumpStarted;

    // ---- Cara sorprendida durante el terremoto (GRAV_SHAKE + GRAV_FALL) ----
    if (gravitySeqState == GRAV_SHAKE || gravitySeqState == GRAV_FALL) {
        if (!player->fatigueOverride)
            player->currentHeadState = Player::HEAD_SURPRISED;
    }

    // Seguridad: evita que Newton escape el borde izquierdo del mundo
    if (player->x < 30.0f) {
        player->x = 30.0f;
        player->velocityX = 0.0f;
    }

    // Camara: sigue al jugador o a la caja rastreada si Zone1 lo pide
    float cameraTarget = player->x;
    if (SceneManager::currentScene == SCENE_ZONE1 &&
        Zone1::cameraFollowBox && !boxes.empty()) {
        cameraTarget = boxes[Zone1::trackedBoxIndex].x;
    }
    cameraX = cameraTarget - 400.0f;
    if (cameraX < 0.0f) cameraX = 0.0f;
}

// ============================================================
//  updateHouses
// ============================================================
void Game::updateHouses(float dt) {
    const float FLOOR_TOP = grassLayer.y + grassLayer.height;   // ~105

    for (auto& h : floatingHouses) {
        h.update(gravityEnabled, dt, FLOOR_TOP);

        // Sonido de impacto con cooldown para evitar multiples sonidos simultaneos
        if (h.justLanded && floorImpactCooldown <= 0.0f) {
            AudioManager::playFloorImpact();
            floorImpactCooldown = 0.45f;   // maximo un impacto cada 0.45 s
        }
    }
    if (floorImpactCooldown > 0.0f) floorImpactCooldown -= dt;
}

// ============================================================
//  updateApple
// ============================================================
void Game::updateApple(float dt) {
    if (apple.state == APPLE_HIDDEN || apple.state == APPLE_DONE) return;

    const float FLOOR_TOP = grassLayer.y + grassLayer.height;

    // Glow y rotacion — activos en casi todos los estados
    apple.glowTimer += dt;
    float rotSpeed = 1.5f;
    float dist = std::abs(apple.x - player->x);
    if (dist < 200.0f) rotSpeed = 3.0f;   // gira mas rapido cuando Newton se acerca
    apple.glowRotation += rotSpeed;
    if (apple.glowRotation > 360.0f) apple.glowRotation -= 360.0f;

    switch (apple.state) {

    case APPLE_ON_TREE:
        // La manzana cuelga del arbol. Cuando Newton se acerca, cae.
        apple.stateTimer += dt;
        if (player->x > treeX - 400.0f) {
            // Empieza a caer del arbol
            apple.state = APPLE_FALLING;
            apple.stateTimer = 0.0f;
            apple.velocityX = 0.0f;
            apple.velocityY = 0.0f;
            // Newton se sorprende al verla caer
            questionMarkTimer = 1.5f;
        }
        break;

    case APPLE_FALLING:
        // Caida dramatica del arbol (gravedad suave para mayor impacto visual)
        apple.velocityY -= 0.20f;    // <- mas lento que las cajas para dar drama
        apple.y += apple.velocityY;

        if (apple.y - apple.height / 2.0f <= FLOOR_TOP) {
            apple.y = FLOOR_TOP + apple.height / 2.0f;
            apple.velocityY = 0.0f;
            apple.state = APPLE_ON_GROUND;
            apple.stateTimer = 0.0f;
            AudioManager::playBoxLand();
        }
        break;

    case APPLE_ON_GROUND:
        // Espera en el suelo a que Newton la recoja
        apple.stateTimer += dt;
        break;

    case APPLE_CARRIED:
        // Sigue a Newton encima de la cabeza (igual que las cajas)
    {
        float headTopY = player->headOffsetY + 35.0f;
        apple.x = player->x;
        apple.y = player->y + headTopY + apple.height / 2.0f - 15.0f;
    }
    break;

    case APPLE_IN_FLIGHT:
        // Fisica post-lanzamiento — ya existe gravedad global
        apple.velocityY -= 0.5f;
        apple.x += apple.velocityX;
        apple.y += apple.velocityY;
        apple.velocityX *= 0.99f;

        if (apple.y - apple.height / 2.0f <= FLOOR_TOP) {
            apple.y = FLOOR_TOP + apple.height / 2.0f;
            apple.velocityX = 0.0f;
            apple.velocityY = 0.0f;
            apple.state = APPLE_DONE;
            AudioManager::playBoxLand();
        }
        break;

    default: break;
    }
}

// ============================================================
//  handlePickupDrop
// ============================================================
void Game::handlePickupDrop() {

    // Zone3: intercepcion de la cuna y el carrito
    if (SceneManager::currentScene == SCENE_ZONE3) {
        if (Zone3::tryInteract(player, boxes, carriedBoxIndex)) return;
    }

    // Entrar a la casa grande
    if (SceneManager::currentScene == SCENE_TUTORIAL &&
        apple.state != APPLE_CARRIED && !player->isCarrying &&
        std::abs(player->x - 1800.0f) < 100.0f && gravitySeqState == GRAV_POST &&
        gravityNarrativeStage >= 5)
    {
        AudioManager::stopWalking();
        AudioManager::playPuerta();   // sonido al entrar

        savedWorldX = player->x;
        savedWorldY = player->y;
        player->x = 340.0f;
        player->y = 120.0f;   // <- mismo HOUSE_NEWTON_Y que en render
        player->velocityX = 0.0f;
        player->velocityY = 0.0f;
        player->stop();
        // Reset completo del estado visual al entrar a la casa
        player->currentHeadState = Player::HEAD_IDLE;
        player->fatigueOverride = false;
        player->pickupEffectActive = false;
        player->isPushing = false;
        player->isCarrying = false;
        carriedBoxIndex = -1;
        fatigueActive = false;
        fatigueTimer = 0.0f;
        fatigueStep = 0;
        heavyPushTimer = 0.0f;
        inHouse = true;

        SceneManager::setScene(SCENE_MAP);
        HouseScreen::init();
        return;
    }

    // ---- Manzana (prioridad sobre cajas) ----
    if (apple.state != APPLE_HIDDEN && apple.state != APPLE_DONE) {

        if (apple.state == APPLE_CARRIED) {
            // LANZAR la manzana -> dispara la secuencia de gravedad
            apple.state = APPLE_IN_FLIGHT;
            player->isCarrying = false;
            player->fatigueOverride = false;
            player->pickupEffectActive = false;
            player->currentHeadState = Player::HEAD_IDLE;

            float dir = player->facingRight ? 1.0f : -1.0f;
            apple.velocityX = dir * 10.0f;
            apple.velocityY = 4.0f;

            AudioManager::playThrow();

            // Inicia la secuencia dramatica
            triggerGravityEvent();

            // Avisar al tutorial que la manzana ya fue interactuada
            TutorialOverlay::appleInteracted = true;
            return;
        }

        if (apple.state == APPLE_ON_GROUND && !player->isCarrying) {
            float dx = std::abs(apple.x - player->x);
            float dy = std::abs(apple.y - player->y);
            if (dx < 80.0f && dy < 100.0f) {
                apple.state = APPLE_CARRIED;
                player->isCarrying = true;
                carriedBoxIndex = -1;
                player->pickupBaseHead = Player::HEAD_IDLE;
                player->pickupEffectTarget = Player::HEAD_SURPRISED;
                player->pickupEffectActive = true;
                player->pickupEffectTimer = 0.8f;
                player->currentHeadState = Player::HEAD_SURPRISED;
                player->stopSprint();

                TutorialOverlay::appleInteracted = true;
                return;
            }
        }
    }

    // ---- Cajas ----
    if (player->isCarrying && apple.state != APPLE_CARRIED) {

        // Solo en Zone2: intentar depositar heno en carreta ANTES de lanzar
        /*if (SceneManager::currentScene == SCENE_ZONE2
            && carriedBoxIndex >= Zone2::FIRST_HAY)
        {
            if (Zone2::tryDepositHay(carriedBoxIndex, boxes)) {
                player->isCarrying = false;
                carriedBoxIndex = -1;
                player->pickupEffectActive = false;
                player->currentHeadState = Player::HEAD_IDLE;
                AudioManager::playBoxLand();
                return;
            }
        }   // <-- ESTA LLAVE FALTABA. Cierra el if de Zone2.*/

        // Lanzamiento normal (todas las zonas)
        bool wasHeavy = (carriedBoxIndex >= 0 &&
            boxes[carriedBoxIndex].mass > 3.0f);

        if (carriedBoxIndex >= 0) {
            Box& box = boxes[carriedBoxIndex];
            box.isBeingCarried = false;
            float throwDir = player->facingRight ? 1.0f : -1.0f;
            float headTopY = player->headOffsetY + 35.0f;
            box.x = player->x + throwDir * (player->width / 2 + box.width / 2 + 6.0f);
            box.y = player->y + headTopY + box.height / 2.0f - 15.0f;
            if (gravityEnabled) {
                box.velocityX = throwDir * 12.0f;
                box.velocityY = 5.0f;
            }
            else {
                box.velocityX = throwDir * 10.0f;
                box.velocityY = 0.0f;
            }
        }

        AudioManager::playThrow();
        player->isCarrying = false;
        player->fatigueOverride = false;
        player->pickupEffectActive = false;
        player->currentHeadState = Player::HEAD_IDLE;
        carriedBoxIndex = -1;

        if (wasHeavy) {
            fatigueActive = true;
            fatigueTimer = 0.0f;
            fatigueStep = 0;
            player->fatigueOverride = true;
            player->currentHeadState = Player::HEAD_SWEAT;
        }
    }
    else if (apple.state != APPLE_CARRIED) {

        // Zone2: E cerca de carreta llena = sacar un fardo
        if (SceneManager::currentScene == SCENE_ZONE2 && Zone2::balesOnCart > 0) {
            if (Zone2::extractHayFromCart(player, boxes)) return;
        }

        for (int i = 0; i < (int)boxes.size(); i++) {
            if (SceneManager::currentScene == SCENE_ZONE2 && i == Zone2::CART_INDEX) continue;
            Box& box = boxes[i];
            if (!box.isMovable || box.isBeingCarried) continue;
            // ... resto igual que antes

            float dx = std::abs(box.x - player->x);
            float dy = std::abs(box.y - player->y);
            if (dx < player->width / 2 + box.width / 2 + 35.0f &&
                dy < player->height / 2 + box.height / 2 + 50.0f)
            {
                box.isBeingCarried = true;
                player->isCarrying = true;
                carriedBoxIndex = i;

                fatigueActive = false;
                fatigueTimer = 0.0f;
                fatigueStep = 0;
                heavyPushTimer = 0.0f;
                player->fatigueOverride = false;
                player->stopSprint();

                if (box.mass <= 3.0f) {
                    player->pickupBaseHead = Player::HEAD_IDLE;
                    player->pickupEffectTarget = Player::HEAD_EFFORT;
                }
                else {
                    player->pickupBaseHead = Player::HEAD_BLUSH;
                    player->pickupEffectTarget = Player::HEAD_EFFORT_BLUSH;
                }
                player->pickupEffectActive = true;
                player->pickupEffectTimer = 1.0f;
                player->currentHeadState = player->pickupEffectTarget;
                break;
            }
        }
    }
}

// ============================================================
//  resolvePlayerBoxCollisions
// ============================================================
void Game::resolvePlayerBoxCollisions() {
    for (int bi = 0; bi < (int)boxes.size(); bi++) {
        Box& box = boxes[bi];
        if (box.isBeingCarried) continue;

        float pLeft = player->x - player->width / 2;
        float pRight = player->x + player->width / 2;
        float pBottom = player->y - player->height / 2;
        float pTop = player->y + player->collisionTopOffset;

        float bLeft = box.x - box.width / 2;
        float bRight = box.x + box.width / 2;
        float bBottom = box.y - box.height / 2;
        float bTop = box.y + box.height / 2;

        if (pRight <= bLeft || pLeft >= bRight) continue;
        if (pTop <= bBottom || pBottom >= bTop) continue;

        float dR = pRight - bLeft, dL = bRight - pLeft;
        float dU = bTop - pBottom, dD = pTop - bBottom;
        float minX = std::min(dR, dL), minY = std::min(dU, dD);

        if (minX < minY) {
            // Horizontal
            if (dR < dL) player->x = bLeft - player->width / 2;
            else          player->x = bRight + player->width / 2;

            if (!player->isCarrying) {
                box.push(player->velocityX);
                if (!box.isMovable) {
                    player->velocityX = 0;
                }
                else {
                    if (player->velocityX > 0 && box.velocityX > player->velocityX)
                        box.velocityX = player->velocityX;
                    else if (player->velocityX < 0 && box.velocityX < player->velocityX)
                        box.velocityX = player->velocityX;
                }
                if (player->isOnGround && player->accelerationX != 0.0f) {
                    player->isPushing = true;
                    player->currentState = PUSH;
                    if (!player->fatigueOverride) {
                        player->currentHeadState = Player::HEAD_EFFORT;
                        player->headOffsetY = 32.0f;
                        player->collisionTopOffset = player->headOffsetY + 35.0f;
                    }
                    currentPushedBoxIndex = bi;
                }
            }
            else {
                player->velocityX = 0;
            }
        }
        else {
            // Vertical
            if (dU < dD) {
                // Newton encima de la caja
                player->y = box.y + box.height / 2 + player->height / 2;
                if (player->velocityY < 0) {
                    player->velocityY = 0;
                    player->isOnGround = true;
                    player->coyoteTimer = 0.15f;
                    if (!player->isCarrying)
                        player->currentState =
                        std::abs(player->velocityX) > 0.2f ? RUN : IDLE;
                }
            }
            else {
                // Caja cayendo encima de Newton -> apartarlo lateralmente
                if (box.velocityY < -2.0f && !player->isCarrying) {
                    float pushDir = (player->x >= box.x) ? 1.0f : -1.0f;
                    player->x += pushDir * (std::abs(dD) + box.width / 2.0f + 4.0f);
                    player->velocityX = pushDir * 3.0f;
                }
                else {
                    player->y = box.y - box.height / 2 - player->collisionTopOffset;
                    if (player->velocityY > 0) player->velocityY = 0;
                }
            }
        }
    }
}

// ============================================================
//  resolveBoxBoxCollisions
// ============================================================
void Game::resolveBoxBoxCollisions() {
    for (int i = 0; i < (int)boxes.size(); i++) {
        for (int j = i + 1; j < (int)boxes.size(); j++) {
            Box& a = boxes[i]; Box& b = boxes[j];
            if (a.isBeingCarried || b.isBeingCarried) continue;

            float aL = a.x - a.width / 2, aR = a.x + a.width / 2;
            float aB = a.y - a.height / 2, aT = a.y + a.height / 2;
            float bL = b.x - b.width / 2, bR = b.x + b.width / 2;
            float bB = b.y - b.height / 2, bT = b.y + b.height / 2;

            if (aR <= bL || aL >= bR || aT <= bB || aB >= bT) continue;

            float dR = aR - bL, dL = bR - aL, dU = bT - aB, dD = aT - bB;
            float minX = std::min(dR, dL), minY = std::min(dU, dD);

            if (minX <= minY) {
                bool aLeft = (dR < dL);
                float sep = aLeft ? dR : dL;
                if (a.isMovable && b.isMovable) {
                    if (aLeft) { a.x -= sep / 2; b.x += sep / 2; }
                    else { a.x += sep / 2; b.x -= sep / 2; }
                    float ma = std::max(a.mass, 0.1f), mb = std::max(b.mass, 0.1f);
                    float va = a.velocityX, vb = b.velocityX;
                    a.velocityX = (va * (ma - mb) + 2 * mb * vb) / (ma + mb);
                    b.velocityX = (vb * (mb - ma) + 2 * ma * va) / (ma + mb);
                    const float MV = 14.0f;
                    a.velocityX = std::max(-MV, std::min(MV, a.velocityX));
                    b.velocityX = std::max(-MV, std::min(MV, b.velocityX));
                }
                else if (a.isMovable) { if (aLeft)a.x -= sep; else a.x += sep; a.velocityX *= -0.3f; }
                else if (b.isMovable) { if (aLeft)b.x += sep; else b.x -= sep; b.velocityX *= -0.3f; }
            }
            else {
                // Apilamiento vertical
                if (dU < dD) {
                    if (a.isMovable && a.velocityY <= 0) {
                        a.y = b.y + b.height / 2 + a.height / 2 + 0.1f;
                        a.velocityY = 0; a.isOnGround = true;
                    }
                    if (b.isMovable && std::abs(a.velocityY) > 3.0f)
                        b.velocityX += (a.velocityX >= 0 ? 1.0f : -1.0f) * 1.5f;
                }
                else {
                    if (b.isMovable && b.velocityY <= 0) {
                        b.y = a.y + a.height / 2 + b.height / 2 + 0.1f;
                        b.velocityY = 0; b.isOnGround = true;
                    }
                    if (a.isMovable && std::abs(b.velocityY) > 3.0f)
                        a.velocityX += (b.velocityX >= 0 ? 1.0f : -1.0f) * 1.5f;
                }
            }
        }
    }
}

// ============================================================
//  updateFatigueSystem
// ============================================================
void Game::updateFatigueSystem(float dt) {
    bool pushingHeavy = (currentPushedBoxIndex >= 0 &&
        currentPushedBoxIndex < (int)boxes.size() &&
        boxes[currentPushedBoxIndex].mass >= 8.0f &&
        player->isPushing);

    if (fatigueActive && player->isPushing) {
        fatigueActive = false;
        fatigueTimer = 0.0f;
        fatigueStep = 0;
        heavyPushTimer = 0.0f;
        player->fatigueOverride = false;
        player->currentHeadState = Player::HEAD_EFFORT;
        // Restaurar headOffsetY al valor normal (previene el flotado)
        player->headOffsetY = 45.0f;
        player->collisionTopOffset = player->headOffsetY + 35.0f;
    }

    if (!fatigueActive) {
        if (pushingHeavy) {
            heavyPushTimer += dt;
            if (heavyPushTimer >= 4.0f && !player->fatigueOverride) {
                player->fatigueOverride = true;
                player->currentHeadState = Player::HEAD_EFFORT_BLUSH;
                player->headOffsetY = 32.0f;
                player->collisionTopOffset = player->headOffsetY + 35.0f;
            }
        }
        else {
            if (heavyPushTimer >= 4.0f) {
                fatigueActive = true;
                fatigueTimer = 0.0f;
                fatigueStep = 0;
                player->fatigueOverride = true;
            }
            heavyPushTimer = 0.0f;
        }
    }

    if (fatigueActive) {
        fatigueTimer += dt;
        switch (fatigueStep) {
        case 0:
            player->currentHeadState = Player::HEAD_SWEAT;
            if (fatigueTimer >= 3.0f) { fatigueStep = 1; fatigueTimer = 0.0f; }
            break;
        case 1:
            player->currentHeadState = Player::HEAD_BLUSH;
            if (fatigueTimer >= 2.0f) { fatigueStep = 2; fatigueTimer = 0.0f; }
            break;
        case 2:
            player->currentHeadState = Player::HEAD_IDLE;
            player->fatigueOverride = false;
            fatigueActive = false;
            fatigueTimer = 0.0f;
            break;
        }
    }
    currentPushedBoxIndex = -1;
}

// ============================================================
//  renderHouses  — solo casas en espacio de PANTALLA (chica, mediana)
//  La casa grande se renderiza en renderGameWorld() con la camara del mundo.
// ============================================================
void Game::renderHouses() {
    // Las casas solo son visibles una vez completado el tutorial.
    // Antes de eso, el mundo se ve "normal".
    if (!TutorialOverlay::isCompleted()) return;
    if (SceneManager::currentScene != SCENE_TUTORIAL) return;

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    for (auto& h : floatingHouses) {
        if (h.isWorldSpace) continue;
        if (h.hasLanded)    continue;

        float sx = h.worldX - cameraX * h.parallaxFactor;
        if (sx + h.width / 2 < 0.0f || sx - h.width / 2 > 800.0f) continue;

        float cy = h.screenY + (h.isFalling ? 0.0f
            : std::sin(h.floatTimer) * h.floatAmp);
        Texture* tex = nullptr;
        switch (h.spriteType) {
        case 0: tex = &houseChicaTex;   break;
        case 1: tex = &houseMedianaTex; break;
        case 2: tex = &houseGrandeTex;  break;
        }
        if (!tex || !tex->isValid()) continue;

        float x1 = sx - h.width / 2, x2 = sx + h.width / 2;
        float y1 = cy - h.height / 2, y2 = cy + h.height / 2;

        glEnable(GL_TEXTURE_2D); tex->bind(); glColor4f(1, 1, 1, 1);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(x1, y1);
        glTexCoord2f(1, 0); glVertex2f(x2, y1);
        glTexCoord2f(1, 1); glVertex2f(x2, y2);
        glTexCoord2f(0, 1); glVertex2f(x1, y2);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }
}

// ============================================================
//  renderApple
// ============================================================
void Game::renderApple() {
    if (apple.state == APPLE_HIDDEN) return;

    bool showGlow = (apple.state == APPLE_ON_TREE ||
        apple.state == APPLE_FALLING ||
        apple.state == APPLE_ON_GROUND ||
        apple.state == APPLE_CARRIED);

    // Glow (debajo de la manzana)
    if (showGlow && appleGlowTex.isValid()) {
        float scale = 1.0f + 0.18f * std::sin(apple.glowTimer * 3.0f);
        float alpha = 0.65f + 0.35f * std::sin(apple.glowTimer * 2.0f);
        float gs = 55.0f / 2.0f;

        glEnable(GL_TEXTURE_2D);
        appleGlowTex.bind();
        glColor4f(1, 1, 1, alpha);
        glPushMatrix();
        glTranslatef(apple.x, apple.y, 0);
        glRotatef(apple.glowRotation, 0, 0, 1);
        glScalef(scale, scale, 1.0f);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(-gs, -gs);
        glTexCoord2f(1, 0); glVertex2f(gs, -gs);
        glTexCoord2f(1, 1); glVertex2f(gs, gs);
        glTexCoord2f(0, 1); glVertex2f(-gs, gs);
        glEnd();
        glPopMatrix();
        glDisable(GL_TEXTURE_2D);
    }

    // Sprite de la manzana
    if (appleTex.isValid()) {
        float aw = apple.width / 2, ah = apple.height / 2;
        glEnable(GL_TEXTURE_2D);
        appleTex.bind();
        glColor3f(1, 1, 1);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(apple.x - aw, apple.y - ah);
        glTexCoord2f(1, 0); glVertex2f(apple.x + aw, apple.y - ah);
        glTexCoord2f(1, 1); glVertex2f(apple.x + aw, apple.y + ah);
        glTexCoord2f(0, 1); glVertex2f(apple.x - aw, apple.y + ah);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }
}

// ============================================================
//  renderGameWorld
// ============================================================
void Game::renderGameWorld() {
    if (player == nullptr) { initGameWorld(); gameWorldReady = true; }
    float shakeX = 0.0f, shakeY = 0.0f;
    if (cameraShakeTimer > 0.0f) {
        float t = cameraShakeTimer / 11.0f;
        shakeX = std::sin(cameraShakeTimer * 35.0f) * cameraShakeIntensity * t;
        shakeY = std::cos(cameraShakeTimer * 28.0f) * cameraShakeIntensity * t * 0.5f;
    }

    // Fondos con shake — suelo y montañas tiemblan igual que el mundo
    cloudsBackLayer.render(cameraX, shakeX * 0.2f, shakeY * 0.3f);
    mountainsLayer.render(cameraX, shakeX * 0.5f, shakeY * 0.6f);
    renderHouses();
    cloudsForwardLayer.render(cameraX, shakeX * 0.7f, shakeY * 0.8f);
    grassLayer.render(cameraX, shakeX, shakeY);  // suelo tiembla igual que el mundo

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(-(cameraX + shakeX), shakeY, 0);  // mundo

    // Plataformas
    glColor3f(0.3f, 0.8f, 0.3f);
    for (auto& p : platforms) p.render();

    // Casa grande en espacio de mundo (con la transformacion de camara)
    if (TutorialOverlay::isCompleted()) {   // <- agregar esta línea
        for (auto& h : floatingHouses) {
            if (!h.isWorldSpace) continue;

            float wy = h.screenY + (h.isFalling ? 0.0f
                : std::sin(h.floatTimer) * h.floatAmp);
            if (!houseGrandeTex.isValid()) continue;

            float x1 = h.worldX - h.width / 2, x2 = h.worldX + h.width / 2;
            float y1 = wy - h.height / 2, y2 = wy + h.height / 2;

            glEnable(GL_TEXTURE_2D); houseGrandeTex.bind(); glColor4f(1, 1, 1, 1);
            glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(x1, y1);
            glTexCoord2f(1, 0); glVertex2f(x2, y1);
            glTexCoord2f(1, 1); glVertex2f(x2, y2);
            glTexCoord2f(0, 1); glVertex2f(x1, y2);
            glEnd();
            glDisable(GL_TEXTURE_2D);
        }
    }

    // Cajas del tutorial
    for (auto& b : boxes) b.render();

    // Arbol y manzana — SOLO en el tutorial
    if (SceneManager::currentScene == SCENE_TUTORIAL) {
        if (treeTex.isValid()) {
            float ts = treeSize / 2.0f;
            glEnable(GL_TEXTURE_2D); treeTex.bind(); glColor3f(1, 1, 1);
            glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(treeX - ts, treeY - ts);
            glTexCoord2f(1, 0); glVertex2f(treeX + ts, treeY - ts);
            glTexCoord2f(1, 1); glVertex2f(treeX + ts, treeY + ts);
            glTexCoord2f(0, 1); glVertex2f(treeX - ts, treeY + ts);
            glEnd();
            glDisable(GL_TEXTURE_2D);
        }
        renderApple();
    }

    // Signo "?" sobre Newton (si esta sorprendido y el timer corre)
    if (questionMarkTimer > 0.0f) {
        float qx = player->x;
        float qy = player->y + player->collisionTopOffset + 15.0f;

        if (questionMarkTex.isValid()) {
            float qs = 24.0f;
            glEnable(GL_TEXTURE_2D); questionMarkTex.bind();
            glColor4f(1, 1, 1, std::min(1.0f, questionMarkTimer * 4.0f));
            glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(qx - qs, qy);
            glTexCoord2f(1, 0); glVertex2f(qx + qs, qy);
            glTexCoord2f(1, 1); glVertex2f(qx + qs, qy + qs * 2);
            glTexCoord2f(0, 1); glVertex2f(qx - qs, qy + qs * 2);
            glEnd();
            glDisable(GL_TEXTURE_2D);
        }
        else {
            // Fallback texto si no hay sprite
            glDisable(GL_TEXTURE_2D);
            glColor3f(1.0f, 0.9f, 0.0f);
            glRasterPos2f(qx - 6.0f, qy + 5.0f);
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, '?');
        }
    }

    // Solo en ZONE1: dibujar una línea vertical de meta en el mundo
    if (SceneManager::currentScene == SCENE_ZONE1) {
        glDisable(GL_TEXTURE_2D);
        glColor4f(1.0f, 0.85f, 0.2f, 0.6f);
        glLineWidth(3.0f);
        glBegin(GL_LINES);
        glVertex2f(5000.0f, 0.0f);
        glVertex2f(5000.0f, 600.0f);
        glEnd();
        glLineWidth(1.0f);
        // Texto "META" encima de la línea
        glColor4f(1.0f, 0.85f, 0.2f, 0.8f);
        glRasterPos2f(5004.0f, 200.0f);
        const char* m = "META";
        for (const char* c = m; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }

    if (gravitySeqState == GRAV_POST) {
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        float t = gravityNarrativeTimer;

        const char* msgs[] = {
            "La manzana cayo... ¿por que siempre hacia abajo y no hacia arriba?",
            "Newton lo descubre: existe una fuerza invisible que atrae a todos los cuerpos.",
            "Esta fuerza depende de la MASA: cuanta mas masa, mas fuerte es la atraccion.",
            "Y de la DISTANCIA: cuanto mas cerca esten dos cuerpos, mas fuerte se atraen.",
            "",   // stage 4: visual de la formula (se dibuja abajo)
            "Dirigete a la casa de Newton para descubrir las tres leyes del movimiento."
        };
        int idx = std::min(gravityNarrativeStage, 5);

        if (idx == 4) {
            // ---- Visual de la formula de gravitacion universal ----
            float fa = std::min(std::fmod(t, 4.0f) * 1.5f, 1.0f);

            // Fondo del panel
            glColor4f(0.05f, 0.05f, 0.18f, fa * 0.92f);
            glBegin(GL_QUADS);
            glVertex2f(30, 490); glVertex2f(770, 490);
            glVertex2f(770, 598); glVertex2f(30, 598);
            glEnd();

            // Dos circulos representando masas (m1 y m2)
            // m1 = manzana (pequeño), m2 = Tierra (grande)
            auto drawCircle = [](float cx, float cy, float r,
                float red, float grn, float blu, float a) {
                    glDisable(GL_TEXTURE_2D);
                    glColor4f(red, grn, blu, a);
                    glBegin(GL_TRIANGLE_FAN);
                    glVertex2f(cx, cy);
                    for (int i = 0; i <= 24; i++) {
                        float ang = 2.0f * 3.14159f * i / 24;
                        glVertex2f(cx + r * std::cos(ang), cy + r * std::sin(ang));
                    }
                    glEnd();
                };

            drawCircle(140, 544, 14, 0.80f, 0.45f, 0.20f, fa);   // m1 (manzana, naranja)
            drawCircle(660, 544, 28, 0.25f, 0.45f, 0.80f, fa);   // m2 (Tierra, azul)

            // Flecha de atraccion entre los dos cuerpos
            glDisable(GL_TEXTURE_2D);
            glColor4f(1.0f, 0.85f, 0.2f, fa);
            glLineWidth(2.5f);
            glBegin(GL_LINES);
            glVertex2f(158, 544); glVertex2f(628, 544);
            glEnd();
            glLineWidth(1.0f);
            // Punta derecha (Tierra atrae manzana)
            glBegin(GL_TRIANGLES);
            glVertex2f(628, 544); glVertex2f(610, 540); glVertex2f(610, 548);
            glEnd();
            // Punta izquierda (manzana atrae Tierra)
            glBegin(GL_TRIANGLES);
            glVertex2f(158, 544); glVertex2f(176, 540); glVertex2f(176, 548);
            glEnd();

            // Etiquetas
            glColor4f(1, 1, 1, fa);
            glRasterPos2f(126, 526); const char* l1 = "m1"; for (const char* c = l1; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
            glRasterPos2f(643, 526); const char* l2 = "m2"; for (const char* c = l2; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
            glRasterPos2f(368, 534); const char* lr = "r";  for (const char* c = lr; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);

            // Formula grande
            glColor4f(1.0f, 0.95f, 0.3f, fa);
            glRasterPos2f(190, 576);
            const char* fmla = "Fg  =  G  x  (m1 x m2)  /  r2       G = 6.674 x 10(-11) N.m2/kg2";
            for (const char* c = fmla; *c; ++c)
                glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);

        }
        else if (idx < 5 && msgs[idx][0] != '\0') {
            float alpha = std::min(std::fmod(t, 4.0f) * 1.5f, 1.0f);
            glColor4f(0.05f, 0.05f, 0.2f, alpha * 0.88f);
            glBegin(GL_QUADS);
            glVertex2f(40, 540); glVertex2f(760, 540);
            glVertex2f(760, 592); glVertex2f(40, 592);
            glEnd();
            glColor4f(1, 0.95f, 0.3f, alpha);
            glRasterPos2f(52.0f, 558.0f);
            for (const char* c = msgs[idx]; *c; ++c)
                glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
        }

        if (idx >= 5) {
            // "Entra a la casa" pulsante
            float pulse = 0.80f + 0.20f * std::sin(t * 3.0f);
            glColor4f(0.05f, 0.05f, 0.2f, 0.88f);
            glBegin(GL_QUADS);
            glVertex2f(40, 540); glVertex2f(760, 540);
            glVertex2f(760, 592); glVertex2f(40, 592);
            glEnd();
            glColor4f(1, 0.9f, 0.5f, pulse);
            glRasterPos2f(138.0f, 558.0f);
            const char* cta = "Dirigete a la casa de Newton para descubrir las tres leyes";
            for (const char* c = cta; *c; ++c)
                glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
        }
    }
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(-(cameraX + shakeX), shakeY, 0);
    // Personaje (siempre al final para que quede encima)
    player->render();
}
