// ============================================================
//  audio_manager.cpp — SDL2_mixer Audio Implementation
// ============================================================
//  Uses SDL2's audio subsystem independently of its video/
//  window subsystem (we use GLFW for windowing). Only
//  SDL_INIT_AUDIO is initialized, so there's no conflict.
//
//  Supported file formats:
//    - Background music: .mp3, .wav, .ogg, .flac
//    - Sound effects:    .wav (recommended for low latency)
//
//  If audio files are not found, the game runs silently.
// ============================================================
#include "audio_manager.h"
#include <iostream>

// ============================================================
//  Initialize SDL audio subsystem and open the mixer device
// ============================================================
void AudioManager::init()
{
    // Initialize ONLY the audio subsystem (no video/events)
    if (SDL_Init(SDL_INIT_AUDIO) < 0) {
        std::cerr << "[Audio] WARNING: SDL_Init(AUDIO) failed: " << SDL_GetError() << "\n";
        return;
    }

    // Open the audio device:
    //   44100 Hz sample rate, default format, 2 channels (stereo), 2048 byte buffer
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        std::cerr << "[Audio] WARNING: Mix_OpenAudio failed: " << Mix_GetError() << "\n";
        return;
    }

    initialized = true;
    std::cout << "[Audio] SDL2_mixer initialized successfully.\n";
}

// ============================================================
//  Load audio assets from the given directory
// ============================================================
//  Expected file layout:
//    <assetsDir>/audio/bgm.mp3       (background music)
//    <assetsDir>/audio/coin.wav      (coin collect SFX)
//    <assetsDir>/audio/hit.wav       (obstacle hit SFX)
//    <assetsDir>/audio/gameover.wav  (game over SFX)
//
//  Missing files are logged but do not cause errors.
void AudioManager::loadAssets(const std::string& assetsDir)
{
    if (!initialized) return;

    std::string audioDir = assetsDir + "/audio/";

    // ── Background music ────────────────────────────────────
    bgm = Mix_LoadMUS((audioDir + "bgm.mp3").c_str());
    if (!bgm) bgm = Mix_LoadMUS((audioDir + "bgm.wav").c_str());
    if (!bgm) {
        std::cerr << "[Audio] NOTE: No background music found at " << audioDir << "bgm.mp3/.wav\n";
    }

    // ── Sound effects ───────────────────────────────────────
    sfxCoinCollect = Mix_LoadWAV((audioDir + "coin.wav").c_str());
    if (!sfxCoinCollect) {
        std::cerr << "[Audio] NOTE: No coin SFX found at " << audioDir << "coin.wav\n";
    }

    sfxObstacleHit = Mix_LoadWAV((audioDir + "hit.wav").c_str());
    if (!sfxObstacleHit) {
        std::cerr << "[Audio] NOTE: No hit SFX found at " << audioDir << "hit.wav\n";
    }

    sfxGameOver = Mix_LoadWAV((audioDir + "gameover.wav").c_str());
    if (!sfxGameOver) {
        std::cerr << "[Audio] NOTE: No game-over SFX found at " << audioDir << "gameover.wav\n";
    }
}

// ── Playback methods ────────────────────────────────────────

void AudioManager::playBGM()
{
    if (bgm) {
        Mix_PlayMusic(bgm, -1);   // -1 = loop indefinitely
        Mix_VolumeMusic(MIX_MAX_VOLUME / 3);  // 33% volume for BGM
    }
}

void AudioManager::stopBGM()
{
    Mix_HaltMusic();
}

void AudioManager::playCoinCollect()
{
    if (sfxCoinCollect) Mix_PlayChannel(-1, sfxCoinCollect, 0);
}

void AudioManager::playObstacleHit()
{
    if (sfxObstacleHit) Mix_PlayChannel(-1, sfxObstacleHit, 0);
}

void AudioManager::playGameOver()
{
    if (sfxGameOver) Mix_PlayChannel(-1, sfxGameOver, 0);
}

// ============================================================
//  Cleanup all audio resources
// ============================================================
void AudioManager::cleanup()
{
    if (bgm)             { Mix_FreeMusic(bgm);            bgm = nullptr; }
    if (sfxCoinCollect)  { Mix_FreeChunk(sfxCoinCollect);  sfxCoinCollect = nullptr; }
    if (sfxObstacleHit)  { Mix_FreeChunk(sfxObstacleHit);  sfxObstacleHit = nullptr; }
    if (sfxGameOver)     { Mix_FreeChunk(sfxGameOver);      sfxGameOver = nullptr; }

    Mix_CloseAudio();
    SDL_Quit();
    initialized = false;
}
