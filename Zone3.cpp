#include "Zone3.h"
#include "HouseScreen.h"
#include "SceneManager.h"
#include "AudioManager.h"
#include <GL/freeglut.h>
#include <cmath>
#include <cstdio>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
static const float PI = 3.14159265f;

// ============================================================
//  Constantes
// ============================================================
const float Zone3::CRADLE_X = 700.0f;
const float Zone3::CRADLE_PIVOT_Y = 320.0f;   // era 280 — sube el pivote
const float Zone3::STRING_LEN = 110.0f;   // era 80  — cuerdas más largas
const float Zone3::SPHERE_R = 24.0f;    // era 14  — esfera ~tamaño Newton
const float Zone3::SPHERE_SPACING = 50.0f;    // era 30  — espacio para la esfera grande
const float Zone3::MAX_ANGLE = 0.65f;   // ~37 grados

const float Zone3::CART_START_X = 2200.0f;
const float Zone3::CART_W = 120.0f;
const float Zone3::CART_H = 26.0f;
const float Zone3::GOAL_X = 3600.0f;
const float Zone3::THROW_VEL = -13.0f;  // caja hacia la izquierda
const float Zone3::REACTION_FORCE = 5.0f;   // era 5.5f

// ============================================================
//  Definicion de estaticos
// ============================================================
bool  Zone3::levelComplete = false;
float Zone3::completionTimer = 0.0f;

CradleState Zone3::cradleState = CRADLE_IDLE;
float       Zone3::cradleTimer = 0.0f;
float       Zone3::angle1 = 0.0f;
float       Zone3::angle5 = 0.0f;

bool  Zone3::newtonOnCart = false;
float Zone3::cartX = Zone3::CART_START_X;
float Zone3::cartVelX = 0.0f;
int   Zone3::throwCount = 0;
bool  Zone3::showImpactArrows = false;
float Zone3::impactArrowTimer = 0.0f;
float Zone3::narrativeTimer = 0.0f;

Zone3EqStage Zone3::eqStage = Z3_EQ_NONE;
float        Zone3::eqTimer = 0.0f;
float        Zone3::storyTimer = 0.0f;
bool         Zone3::cradleActivated = false;
bool         Zone3::cartBoarded = false;

BackgroundLayer Zone3::bgLab;
BackgroundLayer Zone3::bgEstantes;
BackgroundLayer Zone3::bgSuelo;

Texture Zone3::cradleFrameTex;
Texture Zone3::sphereTex;
Texture Zone3::cartRideTex;
Texture Zone3::bubbleTex;

// ============================================================
//  init
// ============================================================
void Zone3::init(std::vector<Platform>& platforms, std::vector<Box>& boxes) {
    platforms.clear();
    boxes.clear();

    const float FLOOR_TOP = 105.0f;
    const float FLOOR_CENTERY = 95.0f;

    // Suelo largo
    platforms.push_back(Platform(5000.0f, FLOOR_CENTERY, 10000.0f, 20.0f, false));
    // Pared izquierda
    platforms.push_back(Platform(-10, 300, 20, 600, false));
    platforms.push_back(Platform(3900, 300, 20, 600, false));  // pared derecha

    // Cajas para lanzar desde el carrito (3 cajas cerca del carrito)
    // Newton las recoge antes de subir
    const float boxY = FLOOR_TOP + 25.0f;
    // Caja ligera — poca reaccion
    boxes.push_back(Box(1750.0f, boxY, 45, 45, 3.0f, true));
    // Caja mediana — reaccion media
    boxes.push_back(Box(1870.0f, boxY, 65, 65, 9.0f, true));
    // Caja pesada — maxima reaccion (Newton nota la diferencia)
    boxes.push_back(Box(1990.0f, boxY, 85, 85, 18.0f, true));

    // ---- Fondo del laboratorio ----
        // fondo_lab.png: 1486x1059 px original
        // Escalado para cubrir los 600px de altura: 1486 * (600/1059) = 842 unidades de ancho
        // Se repite en loop horizontal al scrollear (igual que los fondos del tutorial)
    bgLab.texture.load("assets/fondo_lab.png");
    bgLab.scrollSpeed = 0.4f;     // parallax lento — laboratorio de fondo
    bgLab.y = 0.0f;     // ajusta en negativo si Newton flota sobre el piso visual
    bgLab.width = 842.0f;   // proporcion correcta a 600px de alto
    bgLab.height = 600.0f;

    // bgEstantes y bgSuelo ya no se usan — fondo_lab.png los incluye
    bgEstantes.scrollSpeed = 0.0f;
    bgSuelo.scrollSpeed = 0.0f;
    // (BackgroundLayer::render retorna si la textura no es valida, asi que no hay problema)

    // ---- Reset total ----
    levelComplete = false;
    completionTimer = 0.0f;
    cradleState = CRADLE_IDLE;
    cradleTimer = 0.0f;
    angle1 = 0.0f;
    angle5 = 0.0f;
    newtonOnCart = false;
    cartX = CART_START_X;
    cartVelX = 0.0f;
    throwCount = 0;
    showImpactArrows = false;
    impactArrowTimer = 0.0f;
    eqStage = Z3_EQ_NONE;
    eqTimer = 0.0f;
    storyTimer = 0.0f;
    cradleActivated = false;
    cartBoarded = false;
    narrativeTimer = 0.0f;

}

// ============================================================
//  onKeyDown
// ============================================================
void Zone3::onKeyDown(unsigned char /*key*/) {}

// ============================================================
//  tryInteract  (llamado desde Game::handlePickupDrop)
//  Retorna true si consumio la interaccion (E presionado)
// ============================================================
bool Zone3::tryInteract(Player* player, std::vector<Box>& boxes, int& carriedBoxIndex) {
    if (!player) return false;

    // ---- PRIORIDAD 1: Lanzar desde el carrito ----
    // Si ya esta a bordo y lleva una caja → lanzar (accion-reaccion)
    if (newtonOnCart && player->isCarrying
        && carriedBoxIndex >= 0 && carriedBoxIndex < (int)boxes.size())
    {
        Box& box = boxes[carriedBoxIndex];
        box.isBeingCarried = false;
        box.x = cartX - CART_W / 2.0f - box.width / 2.0f - 5.0f;
        box.y = player->y + 10.0f;
        box.velocityX = THROW_VEL;
        box.velocityY = 2.0f;

        float massScale = 1.0f + std::log(box.mass / 3.0f + 1.0f) * 0.6f;
        float impulse = REACTION_FORCE * massScale;
        cartVelX += impulse;

        player->isCarrying = false;
        player->currentHeadState = Player::HEAD_SURPRISED;
        player->pickupEffectActive = false;
        carriedBoxIndex = -1;

        throwCount++;
        showImpactArrows = true;
        impactArrowTimer = 1.8f;

        if (eqStage == Z3_EQ_CART && throwCount >= 1)
        {
            eqStage = Z3_EQ_COMPLETE; eqTimer = 0.0f;
        }
        return true;
    }

    // ---- PRIORIDAD 2: Subir al carrito ----
    // Funciona con o sin caja en mano
    if (!newtonOnCart) {
        float dx = std::abs(player->x - cartX);
        if (dx < CART_W / 2.0f + player->width / 2.0f + 40.0f) {
            newtonOnCart = true;
            cartBoarded = true;
            player->facingRight = false;
            // NO tocar eqStage — el narrativeTimer controla el avance
            return true;
        }
    }

    // ---- PRIORIDAD 3: Bajar del carrito (sin carga) ----
    if (newtonOnCart && !player->isCarrying) {
        newtonOnCart = false;
        player->x = cartX + CART_W / 2.0f + player->width / 2.0f + 5.0f;
        player->facingRight = true;
        return true;
    }

    // ---- PRIORIDAD 4: Activar o re-activar la cuna ----
    {
        float dx = std::abs(player->x - CRADLE_X);
        if (dx < 130.0f) {
            if (cradleState == CRADLE_IDLE || cradleState == CRADLE_DONE) {
                cradleActivated = true;
                cradleState = CRADLE_SWINGING_IN;
                cradleTimer = 0.0f;
                angle1 = -MAX_ANGLE;

                // Primera activacion: avanzar la narrativa de NONE a CRADLE_1
                if (eqStage == Z3_EQ_NONE) {
                    eqStage = Z3_EQ_CRADLE_1;
                    narrativeTimer = 0.0f;
                    eqTimer = 0.0f;
                }
                // Re-clics posteriores: no tocar eqStage
                return true;
            }
        }
    }

    return false;
}

// ============================================================
//  update
// ============================================================
void Zone3::update(float dt, Player* player,
    std::vector<Platform>& /*platforms*/,
    std::vector<Box>& boxes)
{
    if (!player) return;
    if (levelComplete) {
        completionTimer += dt;
        if (completionTimer >= 5.0f) {
            HouseScreen::unlockDoor(2);
            SceneManager::setScene(SCENE_CREDITS);
        }
        return;
    }

    storyTimer += dt;
    cradleTimer += dt;
    eqTimer += dt;

    // ---- Maquina de estados de la cuna ----
    const float SWING_DUR = 0.75f;   // duracion de un semi-swing

    // ============================================================
    //  Narrativa independiente de la fisica (timer propio)
    //  Los mensajes duran el tiempo suficiente para leerlos
    // ============================================================
    switch (eqStage) {

    case Z3_EQ_NONE:
        // Espera a que el jugador active la cuna (tryInteract lo avanza)
        break;

    case Z3_EQ_CRADLE_1:
        narrativeTimer += dt;
        // Avanza al mensaje 2 cuando la cuna ha completado el primer impacto
        // y el jugador ha tenido 5 segundos para leer
        if (narrativeTimer > 5.0f && cradleState >= CRADLE_SWINGING_OUT) {
            eqStage = Z3_EQ_CRADLE_2;
            narrativeTimer = 0.0f;
        }
        break;

    case Z3_EQ_CRADLE_2:
        narrativeTimer += dt;
        // Avanza al carrito despues de 5 segundos del segundo mensaje
        if (narrativeTimer > 5.0f) {
            eqStage = Z3_EQ_CART;
            narrativeTimer = 0.0f;
        }
        break;

    case Z3_EQ_CART:
    case Z3_EQ_COMPLETE:
        narrativeTimer += dt;
        break;
    }

    switch (cradleState) {
    case CRADLE_IDLE: break;

    case CRADLE_SWINGING_IN:
        // Esfera 1 baja de -MAX_ANGLE a 0
        angle1 = -MAX_ANGLE * std::cos(cradleTimer / SWING_DUR * (PI / 2.0f));
        if (cradleTimer >= SWING_DUR) {
            angle1 = 0.0f;
            cradleState = CRADLE_IMPACT;
            cradleTimer = 0.0f;
        }
        break;

    case CRADLE_IMPACT:
        // Solo transicion fisica — la narrativa avanza por su propio timer en update()
        cradleState = CRADLE_SWINGING_OUT;
        cradleTimer = 0.0f;
        break;

    case CRADLE_SWINGING_OUT:
        // Esfera 5 sube de 0 a MAX_ANGLE
        angle5 = MAX_ANGLE * std::sin(cradleTimer / SWING_DUR * (PI / 2.0f));
        if (cradleTimer >= SWING_DUR) {
            cradleState = CRADLE_OSCILLATING;
            cradleTimer = 0.0f;
        }
        break;

    case CRADLE_OSCILLATING:
    {
        float decay = std::exp(-0.28f * cradleTimer);
        float omega = PI / SWING_DUR;

        // Inicio correcto: en t=0, esfera derecha esta en MAX (recien completo SWINGING_OUT)
        // -cos va de -1 a +1 a -1, etc.
        float raw = -decay * std::cos(omega * cradleTimer);

        // raw < 0 → esfera DERECHA (4) esta fuera, alejandose a la derecha
        // raw > 0 → esfera IZQUIERDA (0) esta fuera, alejandose a la IZQUIERDA
        //
        // En el render:  angle positivo = se mueve a la DERECHA del pivote
        //                angle negativo = se mueve a la IZQUIERDA del pivote
        // Por eso la esfera izquierda usa angulo NEGATIVO cuando sale hacia la izquierda
        angle5 = (raw < 0.0f) ? -raw * MAX_ANGLE : 0.0f;   // positivo = derecha ✓
        angle1 = (raw > 0.0f) ? -raw * MAX_ANGLE : 0.0f;   // NEGATIVO = izquierda ✓

        if (decay < 0.08f || cradleTimer > 8.0f) {
            angle1 = angle5 = 0.0f;
            cradleState = CRADLE_DONE;
            cradleTimer = 0.0f;
        }
    }
    break;

    case CRADLE_DONE:
        break;
    }

    // ---- Carrito ----
    if (newtonOnCart) {
        const float FLOOR_TOP = 105.0f;
        player->x = cartX;
        player->y = FLOOR_TOP + CART_H + player->height / 2.0f;
        player->velocityX = 0.0f;
        player->velocityY = 0.0f;
        player->isOnGround = true;
        player->facingRight = false;   // siempre mirando izquierda en el carrito
    }

    // Fisica del carrito
    if (cartVelX != 0.0f) {
        cartVelX *= 0.985f;                     // friccion suave
        if (std::abs(cartVelX) < 0.05f) cartVelX = 0.0f;
        cartX += cartVelX;
        if (cartX < 200.0f) { cartX = 200.0f; cartVelX = 0.0f; }
    }

    // Timer de flechas de impacto
    if (showImpactArrows) {
        impactArrowTimer -= dt;
        if (impactArrowTimer <= 0.0f) { showImpactArrows = false; impactArrowTimer = 0.0f; }
    }

    // ---- Completar nivel ----
    if (!levelComplete && eqStage == Z3_EQ_COMPLETE && cartX > GOAL_X) {
        levelComplete = true;
        completionTimer = 0.0f;
    }
}

// ============================================================
//  Helpers de render
// ============================================================
void Zone3::drawText(const char* txt, float x, float y,
    float r, float g, float b, float alpha, void* font)
{
    glColor4f(r, g, b, alpha);
    glRasterPos2f(x, y);
    void* f = font ? font : GLUT_BITMAP_HELVETICA_18;
    for (const char* c = txt; *c; ++c) glutBitmapCharacter(f, *c);
}

void Zone3::renderBubble(float cx, float cy, float w, float h, float alpha) {
    if (bubbleTex.isValid()) {
        glEnable(GL_TEXTURE_2D); bubbleTex.bind();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glColor4f(1, 1, 1, alpha);
    }
    else {
        glDisable(GL_TEXTURE_2D);
        glColor4f(0.08f, 0.06f, 0.18f, alpha * 0.88f);
    }
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(cx - w / 2, cy);
    glTexCoord2f(1, 0); glVertex2f(cx + w / 2, cy);
    glTexCoord2f(1, 1); glVertex2f(cx + w / 2, cy + h);
    glTexCoord2f(0, 1); glVertex2f(cx - w / 2, cy + h);
    glEnd();
    if (bubbleTex.isValid()) glDisable(GL_TEXTURE_2D);
}

void Zone3::renderArrow(float fx, float fy, float tx, float ty,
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

void Zone3::renderCircle(float cx, float cy, float radius,
    float r, float g, float b, float alpha, bool filled)
{
    glDisable(GL_TEXTURE_2D);
    glColor4f(r, g, b, alpha);
    const int SEG = 20;
    if (filled) {
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
    }
    else {
        glLineWidth(2.0f);
        glBegin(GL_LINE_LOOP);
    }
    for (int i = 0; i <= SEG; i++) {
        float angle = 2.0f * PI * i / SEG;
        glVertex2f(cx + radius * std::cos(angle), cy + radius * std::sin(angle));
    }
    glEnd();
    if (!filled) glLineWidth(1.0f);
}

// ============================================================
//  renderCradle  (en coordenadas de mundo, con glTranslatef ya aplicado)
// ============================================================
void Zone3::renderCradle(float /*cameraX*/) {
    const float PY = CRADLE_PIVOT_Y;
    const float L = STRING_LEN;
    const float R = SPHERE_R;
    const int N = 5;

    // Barra horizontal superior del marco
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.42f, 0.28f, 0.14f);
    glBegin(GL_QUADS);
    float bx1 = CRADLE_X - N * SPHERE_SPACING / 2 - 10;
    float bx2 = CRADLE_X + N * SPHERE_SPACING / 2 + 10;
    glVertex2f(bx1, PY - 6); glVertex2f(bx2, PY - 6);
    glVertex2f(bx2, PY + 6); glVertex2f(bx1, PY + 6);
    glEnd();

    // Soportes verticales a los lados
    glColor3f(0.35f, 0.22f, 0.10f);
    float legH = 60.0f;
    for (int s = 0; s < 2; s++) {
        float lx = (s == 0) ? bx1 : bx2;
        glBegin(GL_QUADS);
        glVertex2f(lx - 5, PY); glVertex2f(lx + 5, PY);
        glVertex2f(lx + 5, PY + legH); glVertex2f(lx - 5, PY + legH);
        glEnd();
    }

    // Esferas y cuerdas
    for (int i = 0; i < N; i++) {
        float basePivotX = CRADLE_X + (i - 2) * SPHERE_SPACING;

        // Angulo de esta esfera
        float ang = 0.0f;
        if (i == 0)     ang = angle1;   // esfera izquierda
        else if (i == 4) ang = angle5;  // esfera derecha
        // Las 3 del medio siempre en 0

        float sphereX = basePivotX + L * std::sin(ang);
        float sphereY = PY - L * std::cos(ang);

        // Cuerda
        glColor4f(0.7f, 0.7f, 0.7f, 1.0f);
        glLineWidth(1.5f);
        glBegin(GL_LINES);
        glVertex2f(basePivotX, PY);
        glVertex2f(sphereX, sphereY);
        glEnd();
        glLineWidth(1.0f);

        // Esfera
        // Brillo: esfera izquierda (i==0) en movimiento → mas clara
        float bright = (i == 0 || i == 4) ? 0.85f : 0.62f;
        renderCircle(sphereX, sphereY, R, bright, bright, bright, 1.0f);
        renderCircle(sphereX, sphereY, R, 0, 0, 0, 0.8f, false);  // borde

        // Reflejo (pequeno circulo blanco offset)
        renderCircle(sphereX + R * 0.25f, sphereY + R * 0.25f,
            R * 0.25f, 1, 1, 1, 0.5f);
    }

    // Flechas de accion-reaccion durante el impacto (frame de IMPACT)
    if (cradleState == CRADLE_IMPACT || cradleState == CRADLE_OSCILLATING) {
        float sphereL_X = CRADLE_X - 2 * SPHERE_SPACING;   // esfera 0  
        float sphereR_X = CRADLE_X + 2 * SPHERE_SPACING;   // esfera 4
        float arrowY = CRADLE_PIVOT_Y - L - R * 2 - 8;  // encima de las esferas

        // F12: esfera 0 empuja a la derecha
        renderArrow(sphereL_X - 20, arrowY, sphereL_X + 40, arrowY, 0.3f, 0.6f, 1.0f, 0.9f);
        // F21: esfera 4 empuja a la izquierda (reaccion)
        renderArrow(sphereR_X + 20, arrowY, sphereR_X - 40, arrowY, 1.0f, 0.5f, 0.2f, 0.9f);

        // Labels
        drawText("F12", sphereL_X, arrowY + 6, 0.4f, 0.7f, 1.0f, 0.9f, GLUT_BITMAP_HELVETICA_12);
        drawText("F21", sphereR_X + 5, arrowY + 6, 1.0f, 0.6f, 0.2f, 0.9f, GLUT_BITMAP_HELVETICA_12);
    }

    // Prompt si la cuna esta IDLE y Newton esta cerca
    if (cradleState == CRADLE_IDLE) {
        // El prompt lo dibuja renderEquationPanel, no aqui
    }
}

// ============================================================
//  renderCart  (coordenadas de pantalla — llamado con glLoadIdentity)
// ============================================================
void Zone3::renderCart(float cameraX, Player* player) {
    float screenX = cartX - cameraX;
    const float FLOOR_TOP = 105.0f;
    float cartTopY = FLOOR_TOP + CART_H;   // top del carrito en mundo = base de Newton

    glDisable(GL_TEXTURE_2D);

    // ---- Cuerpo del carrito ----
    if (cartRideTex.isValid()) {
        glEnable(GL_TEXTURE_2D); cartRideTex.bind();
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glColor3f(1, 1, 1);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(screenX - CART_W / 2, FLOOR_TOP);
        glTexCoord2f(1, 0); glVertex2f(screenX + CART_W / 2, FLOOR_TOP);
        glTexCoord2f(1, 1); glVertex2f(screenX + CART_W / 2, cartTopY);
        glTexCoord2f(0, 1); glVertex2f(screenX - CART_W / 2, cartTopY);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }
    else {
        // Fallback: tablones de madera oscura
        glColor3f(0.45f, 0.30f, 0.14f);
        glBegin(GL_QUADS);
        glVertex2f(screenX - CART_W / 2, FLOOR_TOP);
        glVertex2f(screenX + CART_W / 2, FLOOR_TOP);
        glVertex2f(screenX + CART_W / 2, cartTopY);
        glVertex2f(screenX - CART_W / 2, cartTopY);
        glEnd();
        // Lineas de tablones
        glColor3f(0.32f, 0.20f, 0.08f);
        glLineWidth(1.5f);
        for (int i = 1; i < 4; i++) {
            float lx = screenX - CART_W / 2 + i * CART_W / 4;
            glBegin(GL_LINES);
            glVertex2f(lx, FLOOR_TOP); glVertex2f(lx, cartTopY);
            glEnd();
        }
        glLineWidth(1.0f);

        // Ruedas (dos circulos)
        float wheelY = FLOOR_TOP;
        float wheelR = 12.0f;
        float wheelOffsets[2] = { -CART_W * 0.32f, CART_W * 0.32f };
        for (int w = 0; w < 2; w++) {
            renderCircle(screenX + wheelOffsets[w], wheelY, wheelR, 0.2f, 0.2f, 0.2f, 1.0f);
            renderCircle(screenX + wheelOffsets[w], wheelY, wheelR * 0.5f, 0.5f, 0.5f, 0.5f, 1.0f);
        }
    }

    // ---- Flechas de accion-reaccion tras lanzar ----
    if (showImpactArrows && throwCount > 0) {
        float alpha = std::min(impactArrowTimer / 1.5f, 1.0f);
        float ay = cartTopY + 52.0f;

        // ---- Diagrama visual: [CAJA] ←F12    F21→ [TU] ----
        float diagramCX = screenX;

        // Cuerpo A: caja (izquierda)
        glDisable(GL_TEXTURE_2D);
        glColor4f(0.7f, 0.5f, 0.2f, alpha);
        glBegin(GL_QUADS);
        glVertex2f(diagramCX - 120, ay);     glVertex2f(diagramCX - 60, ay);
        glVertex2f(diagramCX - 60, ay + 24);   glVertex2f(diagramCX - 120, ay + 24);
        glEnd();
        glColor4f(1, 1, 1, alpha);
        glRasterPos2f(diagramCX - 112, ay + 9);
        const char* lc = "CAJA"; for (const char* c = lc; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);

        // Cuerpo B: tú en el carrito (derecha)
        glColor4f(0.2f, 0.45f, 0.8f, alpha);
        glBegin(GL_QUADS);
        glVertex2f(diagramCX + 60, ay);      glVertex2f(diagramCX + 120, ay);
        glVertex2f(diagramCX + 120, ay + 24);  glVertex2f(diagramCX + 60, ay + 24);
        glEnd();
        glColor4f(1, 1, 1, alpha);
        glRasterPos2f(diagramCX + 74, ay + 9);
        const char* lt = "TU"; for (const char* c = lt; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);

        // Flecha F12 (caja sobre tú → apunta izquierda, accion)
        renderArrow(diagramCX - 60, ay + 12, diagramCX - 130, ay + 12, 0.4f, 0.7f, 1.0f, alpha);
        glColor4f(0.4f, 0.7f, 1.0f, alpha);
        glRasterPos2f(diagramCX - 128, ay + 24);
        const char* f12 = "F12 (Accion)"; for (const char* c = f12; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);

        // Flecha F21 (tú sobre caja → apunta derecha, reaccion)
        renderArrow(diagramCX + 60, ay + 12, diagramCX + 130, ay + 12, 1.0f, 0.55f, 0.2f, alpha);
        glColor4f(1.0f, 0.55f, 0.2f, alpha);
        glRasterPos2f(diagramCX + 62, ay + 24);
        const char* f21 = "F21 (Reaccion)"; for (const char* c = f21; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_10, *c);

        // Ecuacion central
        glColor4f(1.0f, 0.95f, 0.3f, alpha);
        glRasterPos2f(diagramCX - 56, ay + 40);
        const char* eq = "F12 = -F21"; for (const char* c = eq; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }

    // ---- Label de velocidad del carrito ----
    if (std::abs(cartVelX) > 0.5f) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "v = %.1f u/s", cartVelX);
        drawText(buf, screenX - 36.0f, cartTopY + 24.0f, 1, 1, 1, 0.9f, GLUT_BITMAP_HELVETICA_12);
    }

    // ---- Prompt de interaccion ----
    if (!newtonOnCart && player) {
        float dx = std::abs(player->x - cartX);
        if (dx < CART_W / 2.0f + 60.0f) {
            float pulse = 0.75f + 0.25f * std::sin(storyTimer * 4.0f);
            drawText("[ E ] Subir al carrito", screenX - 80.0f, cartTopY + 8.0f,
                1, 0.9f, 0.3f, pulse, GLUT_BITMAP_HELVETICA_12);
        }
    }
    if (newtonOnCart && !player->isCarrying) {
        float pulse = 0.75f + 0.25f * std::sin(storyTimer * 4.0f);
        drawText("[ E ] Bajar  |  Carga una caja y sube para lanzarla",
            screenX - 170.0f, cartTopY + 8.0f, 1, 0.9f, 0.3f, pulse, GLUT_BITMAP_HELVETICA_12);
    }

    // ---- Meta ----
    float metaX = GOAL_X - cameraX;
    glDisable(GL_TEXTURE_2D);
    glColor4f(1.0f, 0.85f, 0.2f, 0.7f);
    glLineWidth(3.0f);
    glBegin(GL_LINES); glVertex2f(metaX, 0); glVertex2f(metaX, 600); glEnd();
    glLineWidth(1.0f);
    glRasterPos2f(metaX + 4.0f, 220.0f);
    const char* m = "META";
    for (const char* c = m; *c; ++c) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);

    // HUD lanzamientos
    char hud[32];
    std::snprintf(hud, sizeof(hud), "Lanzamientos: %d", throwCount);
    glColor4f(0, 0, 0, 0.5f);
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(200, 0); glVertex2f(200, 22); glVertex2f(0, 22);
    glEnd();
    drawText(hud, 6, 6, 1, 1, 1, 0.9f, GLUT_BITMAP_HELVETICA_12);
}

// ============================================================
//  renderEquationPanel
// ============================================================
void Zone3::renderEquationPanel() {
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    float fadeIn = std::min(eqTimer * 1.5f, 1.0f);
    float panH = eqStage == Z3_EQ_COMPLETE ? 106.0f : 68.0f;
    float panBot = 600.0f - panH;
    renderBubble(400.0f, panBot, 760.0f, panH, 0.90f);

    switch (eqStage) {
    case Z3_EQ_NONE:
        drawText("Acercate a la Cuna de Newton y presiona [E] para activarla",
            118, panBot + 46, 0.95f, 0.95f, 0.95f, 0.9f, GLUT_BITMAP_HELVETICA_12);
        drawText("La cuna demostrara como la fuerza se transmite y se invierte",
            136, panBot + 28, 0.8f, 0.8f, 0.8f, 0.8f, GLUT_BITMAP_HELVETICA_12);
        break;
    case Z3_EQ_CRADLE_1:
        drawText("¡La esfera golpeo a las demas y solo la del extremo opuesto salio!",
            98, panBot + 46, 0.4f, 0.8f, 1.0f, fadeIn, GLUT_BITMAP_HELVETICA_12);
        drawText("Las 3 del centro NO se movieron. La fuerza paso de una en una sin perdidas.",
            72, panBot + 28, 0.9f, 0.9f, 0.9f, fadeIn * 0.85f, GLUT_BITMAP_HELVETICA_12);
        drawText("Puedes volver a pulsar [E] sobre la cuna para repetir el experimento",
            112, panBot + 10, 0.8f, 0.8f, 0.8f, fadeIn * 0.75f, GLUT_BITMAP_HELVETICA_12);
        break;
    case Z3_EQ_CRADLE_2:
        drawText("La esfera saliente empujo al grupo — y el grupo la empujo a ella de vuelta.",
            82, panBot + 46, 1.0f, 0.8f, 0.3f, fadeIn, GLUT_BITMAP_HELVETICA_12);
        drawText("Fuerza de la esfera sobre el grupo = Fuerza del grupo sobre la esfera. Igual y opuesta.",
            28, panBot + 28, 0.9f, 0.9f, 0.9f, fadeIn * 0.85f, GLUT_BITMAP_HELVETICA_12);
        drawText("Ahora sube al carrito a la derecha para vivir la 3a Ley en primera persona",
            102, panBot + 10, 0.8f, 0.8f, 0.8f, fadeIn * 0.75f, GLUT_BITMAP_HELVETICA_12);
        break;
    case Z3_EQ_CART:
        drawText("Presiona [E] cerca del carrito para subirte (con o sin caja en mano).",
            110, panBot + 46, 1.0f, 0.75f, 0.2f, fadeIn, GLUT_BITMAP_HELVETICA_12);
        drawText("Encima del carrito: recoge una caja y presiona [E] — la caja saldra a la IZQUIERDA.",
            36, panBot + 28, 0.9f, 0.9f, 0.9f, fadeIn * 0.85f, GLUT_BITMAP_HELVETICA_12);
        drawText("Tu (en el carrito) iras a la DERECHA. Cajas mas pesadas = mayor impulso.",
            102, panBot + 10, 0.8f, 0.8f, 0.8f, fadeIn * 0.75f, GLUT_BITMAP_HELVETICA_12);
        break;
    case Z3_EQ_COMPLETE:
    {
        float pulse = 0.88f + 0.12f * std::sin(eqTimer * 2.5f);
        drawText("TERCERA LEY DE NEWTON  (Accion y Reaccion):",
            200, panBot + 84, 1.0f, 0.85f, 0.2f, pulse, GLUT_BITMAP_HELVETICA_18);
        drawText("F12 = -F21        Toda accion tiene una reaccion igual y de sentido contrario.",
            82, panBot + 64, 1.0f, 1.0f, 1.0f, pulse * 0.95f, GLUT_BITMAP_HELVETICA_12);
        drawText("Las fuerzas SIEMPRE actuan en pares sobre cuerpos distintos y al mismo tiempo.",
            80, panBot + 50, 0.9f, 0.9f, 0.9f, pulse * 0.95f, GLUT_BITMAP_HELVETICA_12);
        drawText("Lleva el carrito hasta la META DORADA para completar el juego",
            152, panBot + 30, 0.9f, 0.9f, 0.9f, pulse * 0.8f, GLUT_BITMAP_HELVETICA_12);
        drawText(levelComplete ? "¡Felicidades! Cargando creditos..."
            : "[E] para subir/bajar del carrito  |  Recoge cajas y subete para lanzarlas",
            72, panBot + 12, 0.8f, 0.8f, 0.8f, pulse * 0.75f, GLUT_BITMAP_HELVETICA_12);
    }
    break;
    }
}

// ============================================================
//  renderCompletionScreen
// ============================================================
void Zone3::renderCompletionScreen() {
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
    glDisable(GL_TEXTURE_2D);
    glColor4f(0, 0, 0, std::min(completionTimer * 0.5f, 0.72f));
    glBegin(GL_QUADS);
    glVertex2f(0, 0); glVertex2f(800, 0); glVertex2f(800, 600); glVertex2f(0, 600);
    glEnd();
    float alpha = std::min(completionTimer * 1.2f, 1.0f);
    float pulse = 0.85f + 0.15f * std::sin(completionTimer * 3.0f);
    renderBubble(400, 288, 560, 106, alpha * 0.95f);
    drawText("¡Has descubierto las tres leyes!", 218, 350,
        1.0f, 0.85f, 0.2f, alpha * pulse, GLUT_BITMAP_TIMES_ROMAN_24);
    drawText("F12 = -F21  —  Cada accion tiene su reaccion.",
        162, 324, 1, 1, 1, alpha, GLUT_BITMAP_HELVETICA_18);
    drawText("Newton estaria orgulloso. Regresa a la casa para ver el resumen.",
        128, 304, 0.8f, 0.9f, 1.0f, alpha * 0.9f, GLUT_BITMAP_HELVETICA_12);
}

// ============================================================
//  render
// ============================================================
void Zone3::render(float cameraX, Player* player, std::vector<Box>& boxes) {
    // ---- Cuna (coordenadas de mundo — aplicar transformacion de camara) ----
    // renderGameWorld ya aplico glTranslatef(-cameraX, 0, 0) antes de llamar render
    // Volvemos a aplicar aqui para la cuna
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(-cameraX, 0, 0);
    renderCradle(cameraX);

    // ---- Carrito y UI (coordenadas de pantalla) ----
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    renderCart(cameraX, player);

    // ---- Panel de ecuacion ----
    renderEquationPanel();

    if (levelComplete) renderCompletionScreen();
}