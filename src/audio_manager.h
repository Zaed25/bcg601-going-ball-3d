// ============================================================
//  audio_manager.h — SDL2_mixer Audio System
// ============================================================
//  Wraps SDL2_mixer for background music (.mp3/.wav) and
//  sound effects (.wav). Gracefully degrades if audio files
//  are missing — the game still runs without sound.
// ============================================================
#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <string>

class AudioManager
{
public:
    bool initialized = false;

    // Background music handle
    Mix_Music* bgm = nullptr;

    // Sound effect handles
    Mix_Chunk* sfxCoinCollect   = nullptr;
    Mix_Chunk* sfxObstacleHit   = nullptr;
    Mix_Chunk* sfxGameOver      = nullptr;

    // Initialize SDL audio subsystem and open mixer
    void init();

    // Load audio files from disk (gracefully handles missing files)
    void loadAssets(const std::string& assetsDir);

    // Playback controls
    void playBGM();
    void stopBGM();
    void playCoinCollect();
    void playObstacleHit();
    void playGameOver();

    // Cleanup
    void cleanup();
};

#endif // AUDIO_MANAGER_H
