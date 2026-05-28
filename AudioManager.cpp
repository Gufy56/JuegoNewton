#include "AudioManager.h"
#include <fmod.h>
#include <cmath>

// ---- Estáticos ----
FMOD_SYSTEM* AudioManager::system = nullptr;
FMOD_SOUND* AudioManager::musicSound = nullptr;
FMOD_SOUND* AudioManager::windSound = nullptr;
FMOD_SOUND* AudioManager::walkSound = nullptr;
FMOD_SOUND* AudioManager::jumpSound = nullptr;
FMOD_SOUND* AudioManager::boxLandSound = nullptr;
FMOD_SOUND* AudioManager::throwSound = nullptr;
FMOD_SOUND* AudioManager::achievedSound = nullptr;
FMOD_SOUND* AudioManager::floorImpactSound = nullptr;
FMOD_SOUND* AudioManager::suspensoSound = nullptr;
FMOD_CHANNEL* AudioManager::musicChannel = nullptr;
FMOD_CHANNEL* AudioManager::windChannel = nullptr;
FMOD_CHANNEL* AudioManager::walkChannel = nullptr;
FMOD_SOUND* AudioManager::temblorSound = nullptr;
FMOD_SOUND* AudioManager::casasSound = nullptr;
FMOD_CHANNEL* AudioManager::casasChannel = nullptr;
FMOD_CHANNEL* AudioManager::suspensoChannel = nullptr;
float         AudioManager::suspensoProgress = 0.0f;
bool          AudioManager::suspensoActive = false;
const float   AudioManager::SUSPENSO_DURATION = 5.0f;
FMOD_SOUND* AudioManager::puertaSound = nullptr;
FMOD_SOUND* AudioManager::chimeneaSound = nullptr;
FMOD_SOUND* AudioManager::pasosMaderaSound = nullptr;
FMOD_CHANNEL* AudioManager::chimeneaChannel = nullptr;
FMOD_CHANNEL* AudioManager::pasosMaderaChannel = nullptr;

float AudioManager::puertaVolume = 0.80f;  // <- ajusta aqui
float AudioManager::chimeneaVolume = 0.30f;  // <- ajusta aqui
float AudioManager::pasosMaderaVolume = 0.60f;  // <- ajusta aqui

float AudioManager::masterVolume = 1.0f;
float AudioManager::musicVolume = 0.04f;
float AudioManager::windVolume = 0.55f;
float AudioManager::sfxVolume = 0.15f;
float AudioManager::walkVolume = 0.07f;

#define FMOD_CHECK(r) (void)(r)

static void tryLoad(FMOD_SYSTEM* sys, const char* path,
    FMOD_MODE mode, FMOD_SOUND** out) {
    *out = nullptr;
    FMOD_RESULT r = FMOD_System_CreateSound(sys, path, mode, nullptr, out);
    if (r != FMOD_OK) *out = nullptr;
}

// ============================================================
void AudioManager::init() {
    FMOD_CHECK(FMOD_System_Create(&system, FMOD_VERSION));
    FMOD_CHECK(FMOD_System_Init(system, 32, FMOD_INIT_NORMAL, nullptr));

    // Sonidos críticos en loop
    FMOD_CHECK(FMOD_System_CreateSound(
        system, "assets/Menu_musica.mp3",
        FMOD_LOOP_NORMAL | FMOD_2D, nullptr, &musicSound));
    FMOD_CHECK(FMOD_System_CreateSound(
        system, "assets/viento-fondo.mp3",
        FMOD_LOOP_NORMAL | FMOD_2D, nullptr, &windSound));
    FMOD_CHECK(FMOD_System_CreateSound(
        system, "assets/walk.mp3",
        FMOD_LOOP_NORMAL | FMOD_2D, nullptr, &walkSound));
    FMOD_CHECK(FMOD_System_CreateSound(
        system, "assets/casas.mp3",
        FMOD_LOOP_NORMAL | FMOD_2D, nullptr, &casasSound));
    FMOD_CHECK(FMOD_System_CreateSound(
        system, "assets/chimenea.mp3",
        FMOD_LOOP_NORMAL | FMOD_2D, nullptr, &chimeneaSound));
    FMOD_CHECK(FMOD_System_CreateSound(
        system, "assets/pasos_madera.mp3",
        FMOD_LOOP_NORMAL | FMOD_2D, nullptr, &pasosMaderaSound));


    // Efectos críticos
    FMOD_CHECK(FMOD_System_CreateSound(
        system, "assets/jump.mp3",
        FMOD_DEFAULT | FMOD_2D, nullptr, &jumpSound));

    // Efectos opcionales — si el archivo falta, simplemente no suenan
    tryLoad(system, "assets/caja_cae.mp3", FMOD_DEFAULT | FMOD_2D, &boxLandSound);
    tryLoad(system, "assets/tirar.mp3", FMOD_DEFAULT | FMOD_2D, &throwSound);
    tryLoad(system, "assets/logrado.mp3", FMOD_DEFAULT | FMOD_2D, &achievedSound);
    tryLoad(system, "assets/floor_impact.mp3", FMOD_DEFAULT | FMOD_2D, &floorImpactSound);
    tryLoad(system, "assets/suspenso_antes_impacto.mp3", FMOD_DEFAULT | FMOD_2D, &suspensoSound);
    tryLoad(system, "assets/temblor.mp3", FMOD_DEFAULT | FMOD_2D, &temblorSound);
    tryLoad(system, "assets/abrir_puerta.mp3", FMOD_DEFAULT | FMOD_2D, &puertaSound);
}

// ============================================================
void AudioManager::update() {
    if (system) FMOD_System_Update(system);
}

// ============================================================
void AudioManager::shutdown() {
    if (musicSound) { FMOD_Sound_Release(musicSound);      musicSound = nullptr; }
    if (windSound) { FMOD_Sound_Release(windSound);       windSound = nullptr; }
    if (walkSound) { FMOD_Sound_Release(walkSound);       walkSound = nullptr; }
    if (jumpSound) { FMOD_Sound_Release(jumpSound);       jumpSound = nullptr; }
    if (boxLandSound) { FMOD_Sound_Release(boxLandSound);    boxLandSound = nullptr; }
    if (throwSound) { FMOD_Sound_Release(throwSound);      throwSound = nullptr; }
    if (achievedSound) { FMOD_Sound_Release(achievedSound);   achievedSound = nullptr; }
    if (floorImpactSound) { FMOD_Sound_Release(floorImpactSound); floorImpactSound = nullptr; }
    if (suspensoSound) { FMOD_Sound_Release(suspensoSound);   suspensoSound = nullptr; }
    if (system) { FMOD_System_Close(system); FMOD_System_Release(system); system = nullptr; }
    if (puertaSound) { FMOD_Sound_Release(puertaSound);      puertaSound = nullptr; }
    if (chimeneaSound) { FMOD_Sound_Release(chimeneaSound);    chimeneaSound = nullptr; }
    if (pasosMaderaSound) { FMOD_Sound_Release(pasosMaderaSound); pasosMaderaSound = nullptr; }
}

// ============================================================
void AudioManager::playMusic() {
    if (!system || !musicSound) return;
    if (musicChannel) {
        FMOD_BOOL playing = 0;
        FMOD_Channel_IsPlaying(musicChannel, &playing);
        if (playing) FMOD_Channel_Stop(musicChannel);
        musicChannel = nullptr;
    }
    FMOD_CHECK(FMOD_System_PlaySound(system, musicSound, nullptr, 0, &musicChannel));
    if (musicChannel) FMOD_Channel_SetVolume(musicChannel, musicVolume * masterVolume);
}
void AudioManager::stopMusic() {
    if (musicChannel) { FMOD_Channel_Stop(musicChannel); musicChannel = nullptr; }
}

// ============================================================
void AudioManager::startWind() {
    if (!system || !windSound) return;
    if (windChannel) {
        FMOD_BOOL p = 0; FMOD_Channel_IsPlaying(windChannel, &p);
        if (p) return;
    }
    FMOD_CHECK(FMOD_System_PlaySound(system, windSound, nullptr, 0, &windChannel));
    if (windChannel) FMOD_Channel_SetVolume(windChannel, windVolume * masterVolume);
}
void AudioManager::stopWind() {
    if (windChannel) { FMOD_Channel_Stop(windChannel); windChannel = nullptr; }
}

// ============================================================
void AudioManager::startWalking() {
    if (!system || !walkSound) return;
    if (walkChannel) {
        FMOD_BOOL p = 0; FMOD_Channel_IsPlaying(walkChannel, &p);
        if (p) return;
    }
    FMOD_CHECK(FMOD_System_PlaySound(system, walkSound, nullptr, 0, &walkChannel));
    if (walkChannel) FMOD_Channel_SetVolume(walkChannel, walkVolume * masterVolume);
}
void AudioManager::updateWalkPitch(float currentSpeed, float baseSpeed) {
    if (!walkChannel) return;
    float ratio = (baseSpeed > 0) ? currentSpeed / baseSpeed : 1.0f;
    float pitch = 0.9f + ratio * 0.7f;
    if (pitch < 0.7f) pitch = 0.7f;
    if (pitch > 1.8f) pitch = 1.8f;
    FMOD_Channel_SetPitch(walkChannel, pitch);
}
void AudioManager::stopWalking() {
    if (walkChannel) { FMOD_Channel_Stop(walkChannel); walkChannel = nullptr; }
}
bool AudioManager::isWalkPlaying() {
    if (!walkChannel) return false;
    FMOD_BOOL p = 0; FMOD_Channel_IsPlaying(walkChannel, &p); return p != 0;
}

// ============================================================
//  Fire-and-forget
// ============================================================
void AudioManager::playJump() {
    if (!system || !jumpSound) return;
    FMOD_CHANNEL* ch = nullptr;
    FMOD_CHECK(FMOD_System_PlaySound(system, jumpSound, nullptr, 0, &ch));
    if (ch) FMOD_Channel_SetVolume(ch, sfxVolume * masterVolume);
}
void AudioManager::playBoxLand() {
    if (!system || !boxLandSound) return;
    FMOD_CHANNEL* ch = nullptr;
    FMOD_CHECK(FMOD_System_PlaySound(system, boxLandSound, nullptr, 0, &ch));
    if (ch) FMOD_Channel_SetVolume(ch, sfxVolume * masterVolume);
}
void AudioManager::playThrow() {
    if (!system || !throwSound) return;
    FMOD_CHANNEL* ch = nullptr;
    FMOD_CHECK(FMOD_System_PlaySound(system, throwSound, nullptr, 0, &ch));
    if (ch) FMOD_Channel_SetVolume(ch, sfxVolume * masterVolume);
}
void AudioManager::playAchieved() {
    if (!system || !achievedSound) return;
    FMOD_CHANNEL* ch = nullptr;
    FMOD_CHECK(FMOD_System_PlaySound(system, achievedSound, nullptr, 0, &ch));
    if (ch) FMOD_Channel_SetVolume(ch, sfxVolume * masterVolume);
}
void AudioManager::playFloorImpact() {
    if (!system || !floorImpactSound) return;
    FMOD_CHANNEL* ch = nullptr;
    FMOD_CHECK(FMOD_System_PlaySound(system, floorImpactSound, nullptr, 0, &ch));

    // Ajusta este multiplicador para subir/bajar el volumen del impacto
    // 1.6f = original (muy alto)
    // 0.6f = mas suave
    const float IMPACT_VOL = 0.3f;   // <- modifica aqui
    if (ch) FMOD_Channel_SetVolume(ch, sfxVolume * masterVolume * IMPACT_VOL);
}

// ============================================================
//  Suspenso — envolvente campana de Gauss con sin(t·π)
//  Volumen: 0 → sube gradualmente → pico → baja → 0  en 5 segundos
// ============================================================
void AudioManager::playSuspenso() {
    if (!system || !suspensoSound) return;
    stopSuspenso();
    FMOD_CHECK(FMOD_System_PlaySound(system, suspensoSound, nullptr, 0, &suspensoChannel));
    if (suspensoChannel) FMOD_Channel_SetVolume(suspensoChannel, 0.0f);
    suspensoProgress = 0.0f;
    suspensoActive = true;
}

void AudioManager::updateSuspenso(float dt) {
    if (!suspensoActive || !suspensoChannel) return;

    suspensoProgress += dt / SUSPENSO_DURATION;
    if (suspensoProgress >= 1.0f) {
        suspensoProgress = 1.0f;
        suspensoActive = false;
    }

    // sin(t·π) da exactamente la forma de campana: 0→1→0 en t=[0,1]
    float vol = std::sin(suspensoProgress * 3.14159f);
    if (vol < 0.0f) vol = 0.0f;

    FMOD_Channel_SetVolume(suspensoChannel, vol * sfxVolume * masterVolume);
}

void AudioManager::stopSuspenso() {
    if (suspensoChannel) { FMOD_Channel_Stop(suspensoChannel); suspensoChannel = nullptr; }
    suspensoActive = false;
}

bool AudioManager::isSuspensoActive() { return suspensoActive; }

void AudioManager::playTemblor() {
    if (!system || !temblorSound) return;
    FMOD_CHANNEL* ch = nullptr;
    FMOD_CHECK(FMOD_System_PlaySound(system, temblorSound, nullptr, 0, &ch));
    if (ch) FMOD_Channel_SetVolume(ch, sfxVolume * masterVolume * 1.8f);
}
void AudioManager::stopAllSounds() {
    stopMusic(); stopWind(); stopWalking(); stopSuspenso(); stopCasasMusic(); stopChimenea(); stopPasosMadera();
}
void AudioManager::setMusicVolume(float vol) {
    if (musicChannel) FMOD_Channel_SetVolume(musicChannel, vol);
}
void AudioManager::playCasasMusic() {
    if (!system || !casasSound) return;
    if (casasChannel) {
        FMOD_BOOL p = 0; FMOD_Channel_IsPlaying(casasChannel, &p);
        if (p) return;
    }
    FMOD_CHECK(FMOD_System_PlaySound(system, casasSound, nullptr, 0, &casasChannel));
    if (casasChannel) FMOD_Channel_SetVolume(casasChannel, musicVolume * masterVolume);
}
void AudioManager::stopCasasMusic() {
    if (casasChannel) { FMOD_Channel_Stop(casasChannel); casasChannel = nullptr; }
}
void AudioManager::playPuerta() {
    if (!system || !puertaSound) return;
    FMOD_CHANNEL* ch = nullptr;
    FMOD_CHECK(FMOD_System_PlaySound(system, puertaSound, nullptr, 0, &ch));
    if (ch) FMOD_Channel_SetVolume(ch, puertaVolume * masterVolume);
}

void AudioManager::startChimenea() {
    if (!system || !chimeneaSound) return;
    if (chimeneaChannel) {
        FMOD_BOOL p = 0; FMOD_Channel_IsPlaying(chimeneaChannel, &p);
        if (p) return;
    }
    FMOD_CHECK(FMOD_System_PlaySound(system, chimeneaSound, nullptr, 0, &chimeneaChannel));
    if (chimeneaChannel) FMOD_Channel_SetVolume(chimeneaChannel, chimeneaVolume * masterVolume);
}

void AudioManager::stopChimenea() {
    if (chimeneaChannel) { FMOD_Channel_Stop(chimeneaChannel); chimeneaChannel = nullptr; }
}

void AudioManager::startPasosMadera() {
    if (!system || !pasosMaderaSound) return;
    if (pasosMaderaChannel) {
        FMOD_BOOL p = 0; FMOD_Channel_IsPlaying(pasosMaderaChannel, &p);
        if (p) return;
    }
    FMOD_CHECK(FMOD_System_PlaySound(system, pasosMaderaSound, nullptr, 0, &pasosMaderaChannel));
    if (pasosMaderaChannel)
        FMOD_Channel_SetVolume(pasosMaderaChannel, pasosMaderaVolume * masterVolume);
}

void AudioManager::stopPasosMadera() {
    if (pasosMaderaChannel) { FMOD_Channel_Stop(pasosMaderaChannel); pasosMaderaChannel = nullptr; }
}

bool AudioManager::isPasosMaderaPlaying() {
    if (!pasosMaderaChannel) return false;
    FMOD_BOOL p = 0; FMOD_Channel_IsPlaying(pasosMaderaChannel, &p); return p != 0;
}