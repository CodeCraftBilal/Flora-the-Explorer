#ifndef FLORATHEEXPLORER_AUDIO_AUDIOMANAGER_H
#define FLORATHEEXPLORER_AUDIO_AUDIOMANAGER_H

#include <aaudio/AAudio.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace flora {

class AssetManager;

enum class SoundEffect : uint8_t {
    ButtonTap = 0,
    BubblePop,
    CollectCorrect,
    CollectHappy,
    TapWrong,
    AgentUpset,
    StageWin,
    GameVictory,
    MissionFail,
    Count
};

/**
 * Native C++ low-latency audio engine powered by Android NDK AAudio.
 * Mixes looping garden background music and up to 8 polyphonic sound effects
 * decoded from PCM WAV assets, plus plant pronunciation (custom WAV or TTS fallback).
 */
class AudioManager {
public:
    using SpeakCallback = std::function<void(const char*)>;

    AudioManager() = default;
    ~AudioManager();

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    void init(AssetManager& assets, SpeakCallback speakCallback);
    void shutdown();

    void pause();
    void resume();
    void update(); // Handles stream reopen on audio device changes (e.g. headphones)

    void playEffect(SoundEffect sfx);
    void playPronunciation(const char* plantKey, const char* fallbackText);

    bool isMusicEnabled() const { return musicEnabled_.load(std::memory_order_relaxed); }
    bool isSfxEnabled() const { return sfxEnabled_.load(std::memory_order_relaxed); }
    bool isVoiceEnabled() const { return voiceEnabled_.load(std::memory_order_relaxed); }

    void setMusicEnabled(bool enabled) { musicEnabled_.store(enabled, std::memory_order_relaxed); }
    void setSfxEnabled(bool enabled) { sfxEnabled_.store(enabled, std::memory_order_relaxed); }
    void setVoiceEnabled(bool enabled) { voiceEnabled_.store(enabled, std::memory_order_relaxed); }

private:
    struct AudioClip {
        std::vector<float> samples;
    };

    struct ActiveVoice {
        const AudioClip* clip = nullptr;
        size_t cursor = 0;
        float gain = 1.0f;
        bool active = false;
    };

    static constexpr int32_t kSampleRate = 22050;
    static constexpr size_t kMaxVoices = 8;

    bool decodeWavMono16(const std::vector<uint8_t>& bytes, AudioClip& outClip) const;
    bool openStream();
    void closeStream();
    void playClip(const AudioClip* clip, float gain);

    static aaudio_data_callback_result_t onAudioDataCallback(
            AAudioStream* stream,
            void* userData,
            void* audioData,
            int32_t numFrames);

    static void onAudioErrorCallback(
            AAudioStream* stream,
            void* userData,
            aaudio_result_t error);

    aaudio_data_callback_result_t renderAudioFrames(float* outBuffer, int32_t numFrames);

    AssetManager* assets_ = nullptr;
    SpeakCallback speakCallback_;

    AudioClip bgmClip_;
    std::array<AudioClip, static_cast<size_t>(SoundEffect::Count)> sfxClips_{};
    std::unordered_map<std::string, AudioClip> pronunciationCache_;

    AAudioStream* stream_ = nullptr;
    std::mutex mixerMutex_;
    size_t bgmCursor_ = 0;
    std::array<ActiveVoice, kMaxVoices> voices_{};

    std::atomic<bool> musicEnabled_{true};
    std::atomic<bool> sfxEnabled_{true};
    std::atomic<bool> voiceEnabled_{true};
    std::atomic<bool> paused_{false};
    std::atomic<bool> needsReopen_{false};
    bool initialized_ = false;
};

} // namespace flora

#endif // FLORATHEEXPLORER_AUDIO_AUDIOMANAGER_H
