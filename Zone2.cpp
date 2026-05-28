#include "Zone2.h"
#include "HouseScreen.h"
#include "SceneManager.h"
#include "AudioManager.h"
#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>
#include <algorithm>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

// ============================================================
//  Constantes
// ============================================================
static const float Z2_FLOOR_TOP = 105.0f;
static const float Z2_FLOOR_CENTERY = 95.0f;
static const float FLOOR_WIDTH = 10000.0f;

static const float CART_START_X = 700.0f;
static const float CART_BASE_MASS = 6.0f;
static const float MASS_PER_BALE = 4.0f;

// Fisica de carreta MAS BAJA que el sprite para evitar que Newton flote
// El sprite visual se dibuja mas alto en render().
static const float CART_W = 160.0f;
static const float CART_H_PHYS = 52.0f;   // altura de la colision (ruedas + base)
static const float CART_H_VIS = 90.0f;   // altura del sprite completo

static const float HAY_W = 50.0f;
static const float HAY_H = 50.0f;
static const float WHEEL_DISPLAY_R = 26.0f;

// Meta — mantenida cercana para que el nivel no sea tedioso
static const float GOAL_X = 2500.0f;

// Zona de boost suave (alternativa a la rampa)
// Cuando la carreta pasa x=1600 recibe un empuje gradual
static const float BOOST_START_X = 1600.0f;
static const float BOOST_END_X = 2200.0f;
static const float BOOST_FORCE = 0.06f;   // unidades/frame adicionales

// ============================================================
//  Gracia al eyectar heno (evita re-absorcion inmediata)
// ============================================================
static int   ejectedHayIndex = -1;
static float ejectedTimer = 0.0f;
static const float EJECT_GRACE = 1.5f;   // segundos de gracia

// ============================================================
//  Estaticos de clase
// ============================================================
int   Zone2::balesOnCart = 0;
float Zone2::cartBaseMass = CART_BASE_MASS;
float Zone2::massPerBale = MASS_PER_BALE;
bool  Zone2::levelComplete = false;
float Zone2::completionTimer = 0.0f;

Zone2EqStage Zone2::eqStage = Z2_EQ_NONE;
float        Zone2::eqTimer = 0.0f;
float        Zone2::storyTimer = 0.0f;
bool         Zone2::hasEverPushed = false;
bool         Zone2::hasBaleDeposited = false;

float Zone2::cartLoadTimer = 0.0f;
float Zone2::cartLoadOffset = 0.0f;
float Zone2::wheelRotation = 0.0f;

Texture Zone2::cartEmptyTex;
Texture Zone2::cartFullTex;
Texture Zone2::wheelTex;
Texture Zone2::bubblePromptTex;
Texture Zone2::hayTex;

BackgroundLayer Zone2::bgSky;
BackgroundLayer Zone2::bgCasa;
BackgroundLayer Zone2::bgTrigoTrasero;
BackgroundLayer Zone2::bgTrigoFrontal;

// ============================================================
//  init
// ============================================================
void Zone2::init(std::vector<Platform>& platforms, std::vector<Box>& boxes) {
    platforms.clear();
    boxes.clear();

    platforms.push_back(Platform(FLOOR_WIDTH / 2.0f, Z2_FLOOR_CENTERY,
        FLOOR_WIDTH, 20.0f, false));
    platforms.push_back(Platform(-10, 300, 20, 600, false));
    platforms.push_back(Platform(2800, 300, 20, 600, false));  // pared derecha
    // Sin rampa — se reemplaza por boost suave en update()

    // ---- Carreta: colision baja, sprite alto ----
    // CART_H_PHYS = 52 → Newton no flota encima
    Box cart(CART_START_X, Z2_FLOOR_TOP + CART_H_PHYS / 2.0f,
        CART_W, CART_H_PHYS, CART_BASE_MASS, true);
    cart.friction = 0.72f;
    boxes.push_back(std::move(cart));

    // ---- Fardos de heno ----
    float hayPos[] = { 300, 200, 400, 350, 250, 450, 150 };
    for (int i = 0; i < TOTAL_BALES; i++) {
        Box hay(hayPos[i], Z2_FLOOR_TOP + HAY_H / 2.0f, HAY_W, HAY_H, 2.5f, true);
        hay.friction = 0.80f;
        boxes.push_back(std::move(hay));
    }

    // ---- Fondos 
    // Casa/granero: ocupa la parte media-alta de la pantalla, completamente estatico
    bgCasa.texture.load("assets/casa_zona2.png");
    bgCasa.scrollSpeed = 0.0f;           // <-- 0 = completamente estatico
    bgCasa.y = 105.0f; bgCasa.width = 800.0f; bgCasa.height = 380.0f;

    // Trigo trasero: entre la casa y el suelo, scrollea lentamente
    bgTrigoTrasero.texture.load("assets/Trigo_trasero_zona2.png");
    bgTrigoTrasero.scrollSpeed = 0.25f;
    bgTrigoTrasero.y = 100.0f; bgTrigoTrasero.width = 100.0f; bgTrigoTrasero.height = 100.0f;
    // (El fix de BackgroundLayer repite los tiles para cubrir 800px)

    // Trigo frontal: justo sobre el suelo, DELANTE de Newton
    // y=0 to y=82 → cubre los pies de Newton (suelo en y=105) sin ocultar el cuerpo
    bgTrigoFrontal.texture.load("assets/Trigo_frontal_zona2.png");
    bgTrigoFrontal.scrollSpeed = 0.85f;
    bgTrigoFrontal.y = 0.0f; bgTrigoFrontal.width = 600.0f; bgTrigoFrontal.height = 115.0f;


    cartEmptyTex.load("assets/canastaV_zona2.png");
    cartFullTex.load("assets/canastaC_zona2.png");
    wheelTex.load("assets/llantas_zona2.png");
    hayTex.load("assets/heno.png");
    bubblePromptTex.load("assets/prompt_bubble.png");

    // ---- Reset total de estado ----
    balesOnCart = 0;
    levelComplete = false;
    completionTimer = 0.0f;
    eqStage = Z2_EQ_NONE;
    eqTimer = 0.0f;
    storyTimer = 0.0f;
    hasEverPushed = false;
    hasBaleDeposited = false;
    cartLoadTimer = 0.0f;
    cartLoadOffset = 0.0f;
    wheelRotation = 0.0f;
    ejectedHayIndex = -1;
    ejectedTimer = 0.0f;
}

void Zone2::unlockNextDoor() {
    HouseScreen::law3Unlocked = true;
    HouseScreen::unlockDoor(2);
}
void Zone2::onKeyDown(unsigned char /*key*/) {}

// ============================================================
//  update
// ============================================================
void Zone2::update(float dt, Player* player,
    std::vector<Platform>& /*platforms*/,
    std::vector<Box>& boxes)
{
    if (!player || boxes.empty()) return;
    if (levelComplete) {
        completionTimer += dt;
        if (completionTimer >= 5.0f) { unlockNextDoor(); SceneManager::setScene(SCENE_MAP); }
        return;
    }

    storyTimer += dt;
    Box& cart = boxes[CART_INDEX];

    // ---- Timer de ruedas ----
    wheelRotation -= cart.velocityX * 3.5f;

    // ---- Rebote al recibir heno ----
    if (cartLoadTimer > 0.0f) {
        cartLoadTimer -= dt;
        float p = 1.0f - (cartLoadTimer / 0.3f);
        cartLoadOffset = -8.0f * std::sin(p * 3.14159f);
        if (cartLoadTimer <= 0.0f) { cartLoadTimer = 0.0f; cartLoadOffset = 0.0f; }
    }

    // ---- Timer de gracia del heno eyectado ----
    if (ejectedTimer > 0.0f) {
        ejectedTimer -= dt;
        if (ejectedTimer <= 0.0f) { ejectedTimer = 0.0f; ejectedHayIndex = -1; }
    }

    // ---- Boost suave en zona de descenso (alternativa a la rampa) ----
    if (cart.x > BOOST_START_X && cart.x < BOOST_END_X && cart.velocityX > 0.0f) {
        // Impulso progresivo que simula ir cuesta abajo
        float progress = (cart.x - BOOST_START_X) / (BOOST_END_X - BOOST_START_X);
        cart.velocityX += BOOST_FORCE * (1.0f + progress);
    }

    // ---- Deposito de heno por colision ----
    for (int i = FIRST_HAY; i < (int)boxes.size(); i++) {
        if (i == ejectedHayIndex) continue;   // en periodo de gracia, no re-absorber
        Box& hay = boxes[i];
        if (hay.x < -9000.0f)   continue;
        if (hay.isBeingCarried) continue;

        float dx = std::abs(hay.x - cart.x);
        float dy = std::abs(hay.y - cart.y);
        bool overlapX = dx < (CART_W + hay.width) / 2.0f + 12.0f;
        bool overlapY = dy < (CART_H_PHYS + hay.height) / 2.0f + 18.0f;

        if (overlapX && overlapY && balesOnCart < MAX_BALES) {
            balesOnCart++;
            cart.mass = CART_BASE_MASS + balesOnCart * MASS_PER_BALE;
            hay.x = -9999.0f; hay.y = -9999.0f;
            hay.velocityX = 0; hay.velocityY = 0;
            cartLoadTimer = 0.3f;
            if (!hasBaleDeposited) {
                hasBaleDeposited = true;
                if (eqStage == Z2_EQ_FORCE) { eqStage = Z2_EQ_MASS; eqTimer = 0.0f; }
            }
        }
    }

    // ---- Deteccion de empuje ----
    bool pushingCart = player->isPushing &&
        std::abs(player->x - cart.x) < (player->width / 2.0f + CART_W / 2.0f + 12.0f);
    if (pushingCart && !hasEverPushed) hasEverPushed = true;

    // ---- Progresion narrativa ----
    switch (eqStage) {
    case Z2_EQ_NONE:
        if (hasEverPushed || storyTimer > 10.0f) { eqStage = Z2_EQ_FORCE; eqTimer = 0.0f; }
        break;
    case Z2_EQ_FORCE:
        eqTimer += dt;
        if (hasBaleDeposited || eqTimer > 20.0f) { eqStage = Z2_EQ_MASS; eqTimer = 0.0f; }
        break;
    case Z2_EQ_MASS:
        eqTimer += dt;
        if ((pushingCart && balesOnCart >= 1 && eqTimer > 3.0f) || eqTimer > 15.0f)
        {
            eqStage = Z2_EQ_ACCEL; eqTimer = 0.0f;
        }
        break;
    case Z2_EQ_ACCEL:
        eqTimer += dt;
        if (eqTimer > 15.0f || balesOnCart >= 3)
        {
            eqStage = Z2_EQ_COMPLETE; eqTimer = 0.0f;
        }
        break;
    case Z2_EQ_COMPLETE:
        eqTimer += dt; break;
    }

    if (!levelComplete && eqStage == Z2_EQ_COMPLETE && cart.x > GOAL_X) {
        levelComplete = true; completionTimer = 0.0f;
    }
}

// ============================================================
//  extractHayFromCart — E cerca de carreta llena = sacar fardo
// ============================================================
bool Zone2::extractHayFromCart(Player* player, std::vector<Box>& boxes) {
    if (!player || balesOnCart <= 0 || boxes.empty()) return false;

    Box& cart = boxes[CART_INDEX];
    float dx = std::abs(player->x - cart.x);
    if (dx > CART_W / 2.0f + player->width / 2.0f + 40.0f) return false;

    // Buscar primer slot de heno absorbido
    for (int i = FIRST_HAY; i < (int)boxes.size(); i++) {
        if (boxes[i].x < -9000.0f) {
            // Eyectar hacia el lado opuesto a donde Newton mira
            // (se aleja de la carreta para no re-absorberse)
            float dir = player->facingRight ? -1.0f : 1.0f;
            boxes[i].x = cart.x + dir * (CART_W / 2.0f + HAY_W + 20.0f);
            boxes[i].y = Z2_FLOOR_TOP + HAY_H / 2.0f;
            // Velocidad inicial suficiente para alejarse antes de que update() corra
            boxes[i].velocityX = dir * 5.0f;
            boxes[i].velocityY = 0.0f;

            balesOnCart--;
            cart.mass = CART_BASE_MASS + balesOnCart * MASS_PER_BALE;

            // Gracia: durante EJECT_GRACE segundos este heno no se re-absorbe
            ejectedHayIndex = i;
            ejectedTimer = EJECT_GRACE;
            return true;
        }
    }
    return false;
}

// ============================================================
//  Helpers de render
// ============================================================
void Zone2::drawText(const char* txt, float x, float y,
    float r, float g, float b, float alpha, void* font)
{
    glColor4f(r, g, b, alpha);
    glRasterPos2f(x, y);
    void* f = font ? font : GLUT_BITMAP_HELVETICA_18;
    for (const char* c = txt; *c; ++c) glutBitmapCharacter(f, *c);
}

void Zone2::renderBubble(float cx, float cy, float w, float h, float alpha) {
    if (bubblePromptTex.isValid()) {
        glEnable(GL_TEXTURE_2D); bubblePromptTex.bind();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glColor4f(1, 1, 1, alpha);
    }
    else {
        glDisable(GL_TEXTURE_2D);
        glColor4f(0.05f, 0.05f, 0.2f, alpha * 0.85f);
    }
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(cx - w / 2, cy);
    glTexCoord2f(1, 0); glVertex2f(cx + w / 2, cy);
    glTexCoord2f(1, 1); glVertex2f(cx + w / 2, cy + h);
    glTexCoord2f(0, 1); glVertex2f(cx - w / 2, cy + h);
    glEnd();
    if (bubblePromptTex.isValid()) glDisable(GL_TEXTURE_2D);
}

void Zone2::renderArrow(float fx, float fy, float tx, float ty,
    float r, float g, float b, float alpha)
{
    glDisable(GL_TEXTURE_2D);
    glColor4f(r, g, b, alpha);
    glLineWidth(3.0f);
    glBegin(GL_LINES); glVertex2f(fx, fy); glVertex2f(tx, ty); glEnd();
    float dx = tx - fx, dy = ty - fy, len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.0f) return;
    float nx = dx / len, ny = dy / len, px = -ny * 6, py = nx * 6;
    glBegin(GL_TRIANGLES);
    glVertex2f(tx, ty);
    glVertex2f(tx - nx * 12 + px, ty - ny * 12 + py);
    glVertex2f(tx - nx * 12 - px, ty - ny * 12 - py);
    glEnd();
    glLineWidth(1.0f);
}

void Zone2::renderForceArrow(float cx, float cy, float velX, float forceDir) {
    if (std::abs(velX) < 0.3f && forceDir == 0) return;
    float ay = cy + 56.0f;
    float aLen = std::min(std::abs(velX) * 12.0f + 30.0f, 100.0f);
    float dir = forceDir != 0 ? forceDir : (velX >= 0 ? 1.0f : -1.0f);
    renderBubble(cx + dir * aLen / 2, ay - 24.0f, aLen + 90.0f, 54.0f, 0.82f);
    renderArrow(cx, ay, cx + dir * aLen, ay, 0.3f, 0.6f, 1.0f, 1.0f);
    drawText("F", cx + dir * (aLen + 8), ay - 5, 0.4f, 0.8f, 1.0f, 1.0f, GLUT_BITMAP_HELVETICA_18);
}

void Zone2::renderMassBar(float cx, float cy) {
    float by = cy + 76.0f;
    float tw = 110.0f;
    renderBubble(cx, by - 18, tw + 34, 48.0f, 0.82f);
    glDisable(GL_TEXTURE_2D);
    glColor4f(0.2f, 0.2f, 0.2f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(cx - tw / 2, by); glVertex2f(cx + tw / 2, by);
    glVertex2f(cx + tw / 2, by + 14); glVertex2f(cx - tw / 2, by + 14);
    glEnd();
    float filled = (float)balesOnCart / (float)MAX_BALES;
    glColor4f(1.0f, 0.7f, 0.2f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2f(cx - tw / 2, by); glVertex2f(cx - tw / 2 + filled * tw, by);
    glVertex2f(cx - tw / 2 + filled * tw, by + 14); glVertex2f(cx - tw / 2, by + 14);
    glEnd();
    char buf[32];
    std::snprintf(buf, sizeof(buf), "m = %.0f kg", CART_BASE_MASS + balesOnCart * MASS_PER_BALE);
    drawText(buf, cx - 42, by - 14, 1, 1, 0.8f, 1.0f, GLUT_BITMAP_HELVETICA_12);
}

void Zone2::renderAccelArrow(float cx, float cy, float accel) {
    if (accel < 0.05f) return;
    float ay = cy + 56.0f;
    float aLen = std::min(accel * 20.0f, 80.0f);
    renderArrow(cx, ay + 22, cx + aLen, ay + 22, 1.0f, 0.85f, 0.15f, 1.0f);
    drawText("a", cx + aLen + 6, ay + 16, 1.0f, 0.9f, 0.2f, 1.0f, GLUT_BITMAP_HELVETICA_18);
}

void Zone2::renderEquationPanel() {
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    float fadeIn = std::min(eqTimer * 1.5f, 1.0f);
    float panH = 0.0f;
    switch (eqStage) {
    case Z2_EQ_NONE:     panH = 52.0f;  break;
    case Z2_EQ_FORCE:    panH = 68.0f;  break;
    case Z2_EQ_MASS:     panH = 68.0f;  break;
    case Z2_EQ_ACCEL:    panH = 68.0f;  break;
    case Z2_EQ_COMPLETE: panH = 106.0f; break;
    }
    float panBot = 600.0f - panH;
    renderBubble(400.0f, panBot, 760.0f, panH, 0.90f);

    switch (eqStage) {
    case Z2_EQ_NONE:
        drawText("Empuja la CARRETA con [A] o [D] para comenzar el experimento",
            112, panBot + 20, 0.95f, 0.95f, 0.95f, 0.9f, GLUT_BITMAP_HELVETICA_12);
        break;
    case Z2_EQ_FORCE:
        drawText("La carreta se mueve — le estas aplicando una FUERZA sobre ella.",
            126, panBot + 46, 0.4f, 0.7f, 1.0f, fadeIn, GLUT_BITMAP_HELVETICA_12);
        drawText("[E] junto a un fardo de heno = cargarlo    |    [E] con heno en mano = lanzarlo a la carreta",
            28, panBot + 28, 0.9f, 0.9f, 0.9f, fadeIn * 0.85f, GLUT_BITMAP_HELVETICA_12);
        drawText("Pon al menos 1 fardo en la carreta para ver como cambia su comportamiento",
            82, panBot + 10, 0.8f, 0.8f, 0.8f, fadeIn * 0.75f, GLUT_BITMAP_HELVETICA_12);
        break;
    case Z2_EQ_MASS:
        drawText("La masa de la carreta aumento — empujala con la misma fuerza de antes. ¿Es mas dificil?",
            28, panBot + 46, 1.0f, 0.75f, 0.25f, fadeIn, GLUT_BITMAP_HELVETICA_12);
        drawText("La MASA es la resistencia de un cuerpo a ser acelerado. Mas masa = mas resistencia.",
            34, panBot + 28, 0.9f, 0.9f, 0.9f, fadeIn * 0.85f, GLUT_BITMAP_HELVETICA_12);
        drawText("[E] cerca de la carreta LLENA = sacar un fardo  |  Carga mas fardos para ver mas diferencia",
            26, panBot + 10, 0.8f, 0.8f, 0.8f, fadeIn * 0.75f, GLUT_BITMAP_HELVETICA_12);
        break;
    case Z2_EQ_ACCEL:
        drawText("Con mas masa, la misma fuerza produce MENOS aceleracion. ¡Esto es F = m x a!",
            88, panBot + 46, 1.0f, 0.9f, 0.3f, fadeIn, GLUT_BITMAP_HELVETICA_12);
        drawText("La flecha amarilla (a) es la aceleracion. Observa como cambia segun la masa.",
            88, panBot + 28, 0.9f, 0.9f, 0.9f, fadeIn * 0.85f, GLUT_BITMAP_HELVETICA_12);
        drawText("[E] junto a la carreta llena = sacar heno  |  Lleva la carreta a la META DORADA ->",
            62, panBot + 10, 0.8f, 0.8f, 0.8f, fadeIn * 0.75f, GLUT_BITMAP_HELVETICA_12);
        break;
    case Z2_EQ_COMPLETE:
    {
        float pulse = 0.88f + 0.12f * std::sin(eqTimer * 2.5f);
        drawText("SEGUNDA LEY DE NEWTON  (Ley de Fuerza y Masa):",
            184, panBot + 84, 1.0f, 0.85f, 0.2f, pulse, GLUT_BITMAP_HELVETICA_18);
        drawText("F = m x a       (Fuerza = Masa  x  Aceleracion)",
            180, panBot + 64, 1.0f, 1.0f, 1.0f, pulse * 0.95f, GLUT_BITMAP_HELVETICA_12);
        drawText("Para acelerar un cuerpo de mayor masa necesitas aplicar mas fuerza.",
            116, panBot + 50, 0.9f, 0.9f, 0.9f, pulse * 0.95f, GLUT_BITMAP_HELVETICA_12);
        drawText("Empuja la CARRETA hasta la linea DORADA de la META para completar el nivel",
            86, panBot + 30, 0.9f, 0.9f, 0.9f, pulse * 0.8f, GLUT_BITMAP_HELVETICA_12);
        drawText(levelComplete ? "Regresando a la casa de Newton..."
            : "[E] junto a la carreta = sacar heno si esta muy pesada",
            156, panBot + 12, 0.8f, 0.8f, 0.8f, pulse * 0.75f, GLUT_BITMAP_HELVETICA_12);
    }
    break;
    }
}

void Zone2::renderCompletionScreen() {
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, std::min(completionTimer * 0.5f, 0.72f));
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(800, 0); glVertex2f(800, 600); glVertex2f(0, 600);
    glEnd();
    float alpha = std::min(completionTimer * 1.2f, 1.0f);
    float pulse = 0.85f + 0.15f * std::sin(completionTimer * 3.0f);
    renderBubble(400, 288, 520, 96, alpha * 0.95f);
    drawText("¡Segunda Ley descubierta!", 228, 340, 1.0f, 0.85f, 0.2f, alpha * pulse, GLUT_BITMAP_TIMES_ROMAN_24);
    drawText("F = m * a  —  Ya no hay secretos sobre la fuerza.", 160, 314, 1, 1, 1, alpha, GLUT_BITMAP_HELVETICA_18);
    drawText("La Ley III se ha desbloqueado en la casa de Newton.", 152, 294, 0.8f, 0.9f, 1.0f, alpha * 0.9f, GLUT_BITMAP_HELVETICA_12);
}

// ============================================================
//  render
// ============================================================
void Zone2::render(float cameraX, Player* player, std::vector<Box>& boxes) {
    if (boxes.empty()) return;

    Box& cart = boxes[CART_INDEX];
    float screenX = cart.x - cameraX;

    // Altura visual: sprite mas alto que la colision
    // cartLoadOffset aplica bounce al recibir heno
    float visualBottom = (cart.y - CART_H_PHYS / 2.0f);          // borde inferior fisico
    float visualCenterY = visualBottom + CART_H_VIS / 2.0f + cartLoadOffset;

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // ---- 1. Trigo frontal ENCIMA de Newton ----
    bgTrigoFrontal.render(cameraX);

    // ---- 2. Ruedas (2x, con rotacion) ----
    if (wheelTex.isValid()) {
        float offsets[2] = { -CART_W * 0.30f, CART_W * 0.30f };
        float wheelCY = visualBottom + WHEEL_DISPLAY_R;
        for (int w = 0; w < 2; w++) {
            float wx = screenX + offsets[w];
            glEnable(GL_TEXTURE_2D); wheelTex.bind();
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glColor4f(1, 1, 1, 1);
            glPushMatrix();
            glTranslatef(wx, wheelCY, 0);
            glRotatef(wheelRotation, 0, 0, 1);
            float r = WHEEL_DISPLAY_R;
            glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(-r, -r);
            glTexCoord2f(1, 0); glVertex2f(r, -r);
            glTexCoord2f(1, 1); glVertex2f(r, r);
            glTexCoord2f(0, 1); glVertex2f(-r, r);
            glEnd();
            glPopMatrix();
            glDisable(GL_TEXTURE_2D);
        }
    }

    // ---- 3. Canasta (vacia o llena) con bounce ----
    Texture& cTex = (balesOnCart > 0) ? cartFullTex : cartEmptyTex;
    if (cTex.isValid()) {
        glEnable(GL_TEXTURE_2D); cTex.bind();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glColor4f(1, 1, 1, 1);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(screenX - CART_W / 2, visualCenterY - CART_H_VIS / 2);
        glTexCoord2f(1, 0); glVertex2f(screenX + CART_W / 2, visualCenterY - CART_H_VIS / 2);
        glTexCoord2f(1, 1); glVertex2f(screenX + CART_W / 2, visualCenterY + CART_H_VIS / 2);
        glTexCoord2f(0, 1); glVertex2f(screenX - CART_W / 2, visualCenterY + CART_H_VIS / 2);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }

    // ---- 4. Fardos de heno sueltos ----
    if (hayTex.isValid()) {
        for (int i = FIRST_HAY; i < (int)boxes.size(); i++) {
            if (boxes[i].x < -9000.0f) continue;
            float hx = boxes[i].x - cameraX;
            float hy = boxes[i].y;
            if (hx < -80 || hx > 880) continue;
            glEnable(GL_TEXTURE_2D); hayTex.bind(); glColor3f(1, 1, 1);
            glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(hx - HAY_W / 2, hy - HAY_H / 2);
            glTexCoord2f(1, 0); glVertex2f(hx + HAY_W / 2, hy - HAY_H / 2);
            glTexCoord2f(1, 1); glVertex2f(hx + HAY_W / 2, hy + HAY_H / 2);
            glTexCoord2f(0, 1); glVertex2f(hx - HAY_W / 2, hy + HAY_H / 2);
            glEnd();
            glDisable(GL_TEXTURE_2D);
        }
    }

    // ---- 5. Meta ----
    {
        float mx = GOAL_X - cameraX;
        glDisable(GL_TEXTURE_2D);
        glColor4f(1.0f, 0.85f, 0.2f, 0.7f);
        glLineWidth(3.0f);
        glBegin(GL_LINES); glVertex2f(mx, 0); glVertex2f(mx, 600); glEnd();
        glLineWidth(1.0f);
        glRasterPos2f(mx + 4, 220);
        const char* m = "META";
        for (const char* c = m; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }

    // ---- 6. Flechas ----
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    if (eqStage >= Z2_EQ_FORCE && std::abs(cart.velocityX) > 0.2f) {
        float fd = player ? (player->facingRight ? 1.0f : -1.0f) : 0.0f;
        renderForceArrow(screenX, visualCenterY, cart.velocityX, fd);
    }
    if (eqStage >= Z2_EQ_MASS) renderMassBar(screenX, visualCenterY);
    if (eqStage >= Z2_EQ_ACCEL && player) {
        float accel = std::abs(player->velocityX) * 1.5f / std::max(cart.mass, 0.1f);
        renderAccelArrow(screenX, visualCenterY, accel);
    }

    // ---- 7. HUD ----
    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, 0.5f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(240, 0); glVertex2f(240, 24); glVertex2f(0, 24);
    glEnd();
    char hbuf[64];
    std::snprintf(hbuf, sizeof(hbuf), "Heno: %d/%d  [E] cerca carreta = sacar", balesOnCart, MAX_BALES);
    drawText(hbuf, 6, 7, 1, 1, 1, 0.9f, GLUT_BITMAP_HELVETICA_12);

    renderEquationPanel();
    if (levelComplete) renderCompletionScreen();
}