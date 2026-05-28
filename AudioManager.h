#pragma once
#include <fmod.h>

class AudioManager {
public:
    static float masterVolume;
    static float musicVolume;
    static float windVolume;
    static float sfxVolume;
    static float walkVolume;
    static float puertaVolume;       // abrir_puerta.mp3   default: 0.80
    static float chimeneaVolume;     // chimenea.mp3        default: 0.30
    static float pasosMaderaVolume;  // pasos_madera.mp3   default: 0.60

    static void init();
    static void shutdown();
    static void update();

    static void playMusic();
    static void stopMusic();
    static void startWind();
    static void stopWind();
    static void startWalking();
    static void updateWalkPitch(float currentSpeed, float baseSpeed);
    static void stopWalking();
    static bool isWalkPlaying();

    // Efectos fire-and-forget
    static void playJump();
    static void playBoxLand();
    static void playThrow();
    static void playAchieved();
    static void playFloorImpact();     // floor_impact.mp3 — casas que caen
    static void playCasasMusic();   // loop, se activa al completar tutorial
    static void stopCasasMusic();

    // Suspenso con envolvente de campana de Gauss
    static void  playSuspenso();              // arranca el sonido
    static void  updateSuspenso(float dt);    // llama cada frame
    static void  stopSuspenso();
    static bool  isSuspensoActive();
    static void playTemblor();
    static void stopAllSounds();
    static void setMusicVolume(float vol);

    static void playPuerta();
    static void startChimenea();
    static void stopChimenea();
    static void startPasosMadera();
    static void stopPasosMadera();
    static bool isPasosMaderaPlaying();

private:
    static FMOD_SYSTEM* system;
    static FMOD_SOUND* musicSound;
    static FMOD_SOUND* windSound;
    static FMOD_SOUND* walkSound;
    static FMOD_SOUND* jumpSound;
    static FMOD_SOUND* boxLandSound;
    static FMOD_SOUND* throwSound;
    static FMOD_SOUND* achievedSound;
    static FMOD_SOUND* floorImpactSound;
    static FMOD_SOUND* suspensoSound;
    static FMOD_SOUND* temblorSound;
    static FMOD_SOUND* casasSound;

    static FMOD_CHANNEL * casasChannel;
    static FMOD_CHANNEL* musicChannel;
    static FMOD_CHANNEL* windChannel;
    static FMOD_CHANNEL* walkChannel;
    static FMOD_CHANNEL* suspensoChannel;

    static FMOD_SOUND* puertaSound;
    static FMOD_SOUND* chimeneaSound;
    static FMOD_SOUND* pasosMaderaSound;
    static FMOD_CHANNEL* chimeneaChannel;
    static FMOD_CHANNEL* pasosMaderaChannel;

    // Progreso de la envolvente del suspenso (0.0 → 1.0 en 5 segundos)
    static float suspensoProgress;
    static bool  suspensoActive;
    static const float SUSPENSO_DURATION;
};