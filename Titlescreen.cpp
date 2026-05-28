#include "TitleScreen.h"
#include "SceneManager.h"
#include <GL/freeglut.h>
#include <cmath>

// ============================================================
//  Definicion de estaticos
// ============================================================

BackgroundLayer TitleScreen::cloudsBackLayer;
BackgroundLayer TitleScreen::mountainsLayer;
BackgroundLayer TitleScreen::cloudsForwardLayer;
BackgroundLayer TitleScreen::grassLayer;

Texture TitleScreen::newtonBodyTexture;
Texture TitleScreen::newtonHeadTexture;
Texture TitleScreen::newtonPointTexture;
Texture TitleScreen::newtonRun1Texture;
Texture TitleScreen::newtonRun2Texture;
Texture TitleScreen::newtonRun3Texture;
Texture TitleScreen::buttonTexture;

float TitleScreen::newtonX = -60.0f;
float TitleScreen::newtonY = 130.0f;  // centro del cuerpo sobre el pasto
// GRASS_TOP(105) + height/2(25) = 130
bool  TitleScreen::newtonArrived = false;

float TitleScreen::walkAnimTimer = 0.0f;
int   TitleScreen::walkFrame = 0;
int   TitleScreen::walkSequence[4] = { 0, 1, 2, 1 };

float TitleScreen::idleTimer = 0.0f;
float TitleScreen::headOffsetY = 45.0f;  // igual que Player en idle
float TitleScreen::headRotation = 0.0f;

float TitleScreen::idleTimeout = 0.0f;
bool  TitleScreen::newtonPointing = false;
float TitleScreen::pointingTimer = 0.0f;

float TitleScreen::buttonPulse = 0.0f;
bool  TitleScreen::buttonHovered = false;

// ============================================================
//  Constantes — mismas dimensiones que Player
// ============================================================

static const float NEWTON_W = 50.0f;   // igual que Player::width
static const float NEWTON_H = 50.0f;   // igual que Player::height
static const float HEAD_W = 70.0f;   // igual que Player
static const float HEAD_H = 70.0f;
static const float HEAD_OFFSET_BASE = 45.0f; // igual que Player en idle

// Sprite de apuntando
// -- Para hacer el sprite mas ancho:  sube POINT_W
// -- Para hacer el sprite mas alto:   sube POINT_H
// -- Para moverlo a la derecha:       sube POINT_SHIFT_RIGHT (mueve el quad completo)
// -- Para subirlo:                    sube POINT_SHIFT_UP
static const float POINT_W = 100.5f;   // <-- ancho total del sprite
static const float POINT_H = 110.0f;   // <-- alto total (mas que el idle para el brazo)
static const float POINT_SHIFT_RIGHT = 10.0f;   // <-- desplazamiento horizontal del quad
static const float POINT_SHIFT_UP = 1.0f;    // <-- desplazamiento vertical del quad

// Destino de Newton al caminar
static const float NEWTON_DEST_X = 200.0f;
static const float NEWTON_WALK_SPD = 2.5f;

// Boton centrado en pantalla
static const float BTN_CX = 400.0f;
static const float BTN_CY = 300.0f;
static const float BTN_W = 180.0f;
static const float BTN_H = 50.0f;

// Segundos de inactividad antes de que Newton señale
static const float IDLE_TIMEOUT_SECS = 4.0f;

// ============================================================
//  init
// ============================================================

void TitleScreen::init() {

    // Fondo estatico — mismos assets del juego
    cloudsBackLayer.texture.load("assets/bg_clouds_back.png");
    cloudsBackLayer.scrollSpeed = 0.0f;   // estatico en el titulo
    cloudsBackLayer.y = 0.0f;
    cloudsBackLayer.width = 800.0f;
    cloudsBackLayer.height = 600.0f;

    mountainsLayer.texture.load("assets/bg_mountains.png");
    mountainsLayer.scrollSpeed = 0.0f;
    mountainsLayer.y = 10.0f;
    mountainsLayer.width = 800.0f;
    mountainsLayer.height = 600.0f;

    cloudsForwardLayer.texture.load("assets/bg_clouds_front.png");
    cloudsForwardLayer.scrollSpeed = 0.0f;
    cloudsForwardLayer.y = 300.0f;
    cloudsForwardLayer.width = 800.0f;
    cloudsForwardLayer.height = 300.0f;

    grassLayer.texture.load("assets/bg_grass.png");
    grassLayer.scrollSpeed = 0.0f;
    grassLayer.y = -75.0f;
    grassLayer.width = 800.0f;
    grassLayer.height = 180.0f;

    // Texturas de Newton — mismos assets que el jugador
    newtonBodyTexture.load("assets/idle.png");
    newtonHeadTexture.load("assets/head_idle.png");
    newtonPointTexture.load("assets/newton_point.png");
    newtonRun1Texture.load("assets/run1.png");
    newtonRun2Texture.load("assets/run2.png");
    newtonRun3Texture.load("assets/run3.png");
    buttonTexture.load("assets/boton_iniciar.png");

    // Reset de estado
    newtonX = -60.0f;
    newtonY = 130.0f;
    newtonArrived = false;
    walkAnimTimer = 0.0f;
    walkFrame = 0;

    idleTimer = 0.0f;
    headOffsetY = HEAD_OFFSET_BASE;
    headRotation = 0.0f;

    idleTimeout = 0.0f;
    newtonPointing = false;
    pointingTimer = 0.0f;
    buttonPulse = 0.0f;
    buttonHovered = false;
}

// ============================================================
//  update
// ============================================================

void TitleScreen::update(float dt) {

    // El fondo NO se mueve en la pantalla de titulo
    // (scrollSpeed = 0 en todas las capas, render(0) siempre)

    buttonPulse += dt * 3.0f;

    // ---- Newton camina hasta su destino ----
    if (!newtonArrived) {

        newtonX += NEWTON_WALK_SPD;

        // Animacion de caminar — igual que Player (timer proporcional)
        walkAnimTimer += 0.08f;
        if (walkAnimTimer >= 1.0f) {
            walkFrame = (walkFrame + 1) % 4;
            walkAnimTimer = 0.0f;
        }

        if (newtonX >= NEWTON_DEST_X) {
            newtonX = NEWTON_DEST_X;
            newtonArrived = true;
            idleTimer = 0.0f;
            headOffsetY = HEAD_OFFSET_BASE;
            headRotation = 0.0f;
        }
        return;
    }

    // ---- Idle — misma logica que Player::update en estado IDLE ----
    idleTimer += 0.05f;                               // igual que Player
    headOffsetY = HEAD_OFFSET_BASE + std::sin(idleTimer) * 2.5f; // igual que Player

    if (!newtonPointing) {
        headRotation = 0.0f; // sin rotacion en idle normal
    }

    // ---- Idle timeout ----
    idleTimeout += dt;
    if (idleTimeout >= IDLE_TIMEOUT_SECS && !newtonPointing) {
        newtonPointing = true;
        pointingTimer = 0.0f;
        // headRotation se animara suavemente hacia el objetivo en el bloque de abajo
    }

    if (newtonPointing) {
        // Animar la rotacion de la cabeza suavemente hacia 32 grados
        // (apunta hacia la derecha-arriba donde esta el boton)
        float targetRotation = 32.0f;
        float rotSpeed = 180.0f * dt; // grados por segundo — giro rapido pero visible
        float diff = targetRotation - headRotation;
        if (std::abs(diff) <= rotSpeed)
            headRotation = targetRotation;
        else
            headRotation += (diff > 0.0f ? 1.0f : -1.0f) * rotSpeed;

        pointingTimer += dt;
        if (pointingTimer > 2.5f) {
            newtonPointing = false;
            pointingTimer = 0.0f;
            idleTimeout = 0.0f;
            // Rotar suavemente de vuelta a 0 — se hace en el bloque idle de arriba
        }
    }
    else {
        // Volver suavemente a 0 cuando termina de señalar
        if (headRotation != 0.0f) {
            float rotSpeed = 180.0f * dt;
            float diff = 0.0f - headRotation;
            if (std::abs(diff) <= rotSpeed)
                headRotation = 0.0f;
            else
                headRotation += (diff > 0.0f ? 1.0f : -1.0f) * rotSpeed;
        }
    }
}

// ============================================================
//  render
// ============================================================

void TitleScreen::render() {
    glClear(GL_COLOR_BUFFER_BIT);

    renderBackground();
    renderTitle(); // descomenta cuando tengas el sprite del titulo
    renderButton();
    renderNewton();

    glutSwapBuffers();
}

// ============================================================
//  renderBackground — fondo estatico (scroll = 0)
// ============================================================

void TitleScreen::renderBackground() {
    cloudsBackLayer.render(0.0f);
    mountainsLayer.render(0.0f);
    cloudsForwardLayer.render(0.0f);
    grassLayer.render(0.0f);
}

// ============================================================
//  renderTitle — COMENTADO hasta tener el sprite
// ============================================================

void TitleScreen::renderTitle() {
    // TODO: cargar en init(): titleTexture.load("assets/title.png");
    // Dibujar centrado con animacion de caida + pulso.
}


// ============================================================
//  renderButton
// ============================================================

void TitleScreen::renderButton() {
    if (!buttonTexture.isValid()) return;   // fallback si no carga

    float bScale = 2.0f + std::sin(buttonPulse) * 0.04f;
    float hw = (BTN_W * bScale) / 2.0f;
    float hh = (BTN_H * bScale) / 2.0f;

    glEnable(GL_TEXTURE_2D);
    buttonTexture.bind();
    // Tinte amarillo si hover, blanco si no
    if (buttonHovered) glColor4f(1.0f, 0.92f, 0.3f, 1.0f);
    else               glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(BTN_CX - hw, BTN_CY - hh);
    glTexCoord2f(1, 0); glVertex2f(BTN_CX + hw, BTN_CY - hh);
    glTexCoord2f(1, 1); glVertex2f(BTN_CX + hw, BTN_CY + hh);
    glTexCoord2f(0, 1); glVertex2f(BTN_CX - hw, BTN_CY + hh);
    glEnd();
    glDisable(GL_TEXTURE_2D);
}


// ============================================================
//  renderNewton
//  Replica exactamente la logica de Player::render()
//  newtonY = centro del cuerpo, igual que Player::y
// ============================================================

void TitleScreen::renderNewton() {

    float nx = newtonX;
    float ny = newtonY; // centro del cuerpo — igual que Player::y

    // pie del personaje — punto fijo de anclaje que nunca cambia
    float footY = ny - NEWTON_H / 2.0f;

    // -------------------------------------------------------
    // CUERPO — segun el estado
    // -------------------------------------------------------

    Texture* bodyTex = &newtonBodyTexture;

    if (!newtonArrived) {
        switch (walkSequence[walkFrame]) {
        case 0: bodyTex = &newtonRun1Texture; break;
        case 1: bodyTex = &newtonRun2Texture; break;
        case 2: bodyTex = &newtonRun3Texture; break;
        default: bodyTex = &newtonRun1Texture; break;
        }
    }
    else if (newtonPointing) {
        bodyTex = &newtonPointTexture;
    }
    else {
        bodyTex = &newtonBodyTexture;
    }

    float x1, x2, y1, y2;

    if (newtonPointing) {
        // Anclar desde el pie hacia arriba
        // POINT_SHIFT_RIGHT mueve todo el quad a la derecha
        // POINT_SHIFT_UP    sube todo el quad
        y1 = footY + POINT_SHIFT_UP;
        y2 = footY + POINT_H + POINT_SHIFT_UP;
        x1 = nx - POINT_W * 0.35f + POINT_SHIFT_RIGHT;
        x2 = nx + POINT_W * 0.65f + POINT_SHIFT_RIGHT;
    }
    else {
        // Comportamiento normal centrado en ny
        y1 = ny - NEWTON_H / 2.0f;
        y2 = ny + NEWTON_H / 2.0f;
        x1 = nx - NEWTON_W / 2.0f;
        x2 = nx + NEWTON_W / 2.0f;
    }

    glEnable(GL_TEXTURE_2D);
    bodyTex->bind();
    glColor3f(1.0f, 1.0f, 1.0f);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(x1, y1);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(x2, y1);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(x2, y2);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(x1, y2);
    glEnd();

    glDisable(GL_TEXTURE_2D);

    // -------------------------------------------------------
    // CABEZA — se dibuja siempre, incluso al apuntar
    // Al apuntar, headOffsetY sube un poco para quedar sobre el sprite
    // -------------------------------------------------------

    // Coordenadas de la cabeza
    // -- Para mover la cabeza horizontalmente al apuntar: cambia POINT_HEAD_OFFSET_X
    // -- Para mover la cabeza verticalmente al apuntar:   cambia POINT_HEAD_OFFSET_Y
    static const float POINT_HEAD_OFFSET_X = -5.0f;   // <-- ajusta horizontal
    static const float POINT_HEAD_OFFSET_Y = 5.0f;   // <-- ajusta vertical

    float headX = nx + (newtonPointing ? POINT_HEAD_OFFSET_X : 0.0f);
    float headY = ny + headOffsetY + (newtonPointing ? POINT_HEAD_OFFSET_Y : 0.0f);

    float hx1 = headX - HEAD_W / 2.0f;
    float hx2 = headX + HEAD_W / 2.0f;
    float hy1 = headY - HEAD_H / 2.0f;
    float hy2 = headY + HEAD_H / 2.0f;

    glEnable(GL_TEXTURE_2D);
    newtonHeadTexture.bind();
    glColor3f(1.0f, 1.0f, 1.0f);

    glPushMatrix();
    glTranslatef(headX, headY, 0.0f);
    glRotatef(headRotation, 0.0f, 0.0f, 1.0f);
    glTranslatef(-headX, -headY, 0.0f);

    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex2f(hx1, hy1);
    glTexCoord2f(1.0f, 0.0f); glVertex2f(hx2, hy1);
    glTexCoord2f(1.0f, 1.0f); glVertex2f(hx2, hy2);
    glTexCoord2f(0.0f, 1.0f); glVertex2f(hx1, hy2);
    glEnd();

    glPopMatrix();
    glDisable(GL_TEXTURE_2D);
}

// ============================================================
//  renderText
// ============================================================

void TitleScreen::renderText(const char* text, float x, float y,
    float scale, float r, float g, float b) {
    glColor3f(r, g, b);
    glPushMatrix();
    glTranslatef(x, y, 0.0f);
    glScalef(scale, scale, 1.0f);
    for (const char* c = text; *c != '\0'; c++) {
        glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
    }
    glPopMatrix();
}

// ============================================================
//  isMouseOverButton
// ============================================================

bool TitleScreen::isMouseOverButton(int mx, int my) {
    // GLUT Y=0 esta arriba, OpenGL Y=0 esta abajo
    float gy = 600.0f - (float)my;
    return (mx >= BTN_CX - BTN_W / 2.0f && mx <= BTN_CX + BTN_W / 2.0f &&
        gy >= BTN_CY - BTN_H / 2.0f && gy <= BTN_CY + BTN_H / 2.0f);
}

// ============================================================
//  keyDown
// ============================================================

void TitleScreen::keyDown(unsigned char key) {
    if (!newtonArrived) return; // ignora input mientras Newton camina

    idleTimeout = 0.0f;
    newtonPointing = false;
    pointingTimer = 0.0f;
    headRotation = 0.0f;

    if (key == ' ' || key == 13) {
        SceneManager::setScene(SCENE_TUTORIAL);
    }
}

// ============================================================
//  mouseClick
// ============================================================

void TitleScreen::mouseClick(int button, int state, int mx, int my) {
    if (!newtonArrived) return;

    idleTimeout = 0.0f;
    newtonPointing = false;
    pointingTimer = 0.0f;
    headRotation = 0.0f;

    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        if (isMouseOverButton(mx, my)) {
            SceneManager::setScene(SCENE_TUTORIAL);  // era SCENE_ZONE1, inconsistente con keyDown
        }
    }
}