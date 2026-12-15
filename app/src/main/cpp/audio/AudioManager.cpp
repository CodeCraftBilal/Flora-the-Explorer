#include "audio/AudioManager.h"

#include <algorithm>
#include <cstring>

#include "AndroidOut.h"
#include "assets/AssetManager.h"

namespace flora {

namespace {

uint16_t readLE16(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

uint32_t readLE32(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

constexpr const char* kSfxAssetPaths[static_cast<size_t>(SoundEffect::Count)] = {
    "audio/effects/btn_tap.wav",
    "audio/effects/bubble_pop.wav",
    "audio/effects/collect_correct.wav",
    "audio/effects/collect_happy.wav",
    "audio/effects/tap_wrong.wav",
    "audio/effects/agent_upset.wav",
    "audio/effects/stage_win.wav",
    "audio/effects/game_victory.wav",
    "audio/effects/mission_fail.wav"
};

} // namespace

AudioManager::~AudioManager() {
    shutdown();
}

bool AudioManager::decodeWavMono16(const std::vector<uint8_t>& bytes, AudioClip& outClip) const {
    outClip.samples.clear();
    if (bytes.size() < 44) return false;
    if (std::memcmp(bytes.data(), "RIFF", 4) != 0 ||
        std::memcmp(bytes.data() + 8, "WAVE", 4) != 0) {
        return false;
    }

    uint16_t audioFormat = 0;
    uint16_t channels = 1;
    uint16_t bitsPerSample = 16;
    const uint8_t* pcmData = nullptr;
    uint32_t pcmSize = 0;

    size_t pos = 12;
    while (pos + 8 <= bytes.size()) {
        const uint8_t* id = bytes.data() + pos;
        uint32_t chunkSize = readLE32(bytes.data() + pos + 4);
        pos += 8;
        if (pos + chunkSize > bytes.size()) break;

        if (std::memcmp(id, "fmt ", 4) == 0 && chunkSize >= 16) {
            audioFormat = readLE16(bytes.data() + pos);
            channels = readLE16(bytes.data() + pos + 2);
            bitsPerSample = readLE16(bytes.data() + pos + 14);
        } else if (std::memcmp(id, "data", 4) == 0) {
            pcmData = bytes.data() + pos;
            pcmSize = chunkSize;
        }
        pos += chunkSize + (chunkSize & 1u);
    }

    if (audioFormat != 1 || bitsPerSample != 16 || !pcmData || pcmSize < 2 || channels == 0) {
        return false;
    }

    size_t frameCount = pcmSize / (sizeof(int16_t) * channels);
    outClip.samples.resize(frameCount);
    const auto* src = reinterpret_cast<const int16_t*>(pcmData);
    for (size_t i = 0; i < frameCount; ++i) {
        int32_t sum = 0;
        for (uint16_t ch = 0; ch < channels; ++ch) {
            sum += src[i * channels + ch];
        }
        outClip.samples[i] = static_cast<float>(sum) / (32768.0f * static_cast<float>(channels));
    }
    return !outClip.samples.empty();
}

void AudioManager::init(AssetManager& assets, SpeakCallback speakCallback) {
    shutdown();
    assets_ = &assets;
    speakCallback_ = std::move(speakCallback);

    std::vector<uint8_t> raw;
    if (assets.readBinaryFile("audio/music/garden_melody.wav", raw)) {
        decodeWavMono16(raw, bgmClip_);
    }

    for (size_t i = 0; i < sfxClips_.size(); ++i) {
        if (assets.readBinaryFile(kSfxAssetPaths[i], raw)) {
            decodeWavMono16(raw, sfxClips_[i]);
        }
    }

    initialized_ = true;
    paused_.store(false, std::memory_order_relaxed);
    openStream();
}

void AudioManager::shutdown() {
    closeStream();
    initialized_ = false;
    assets_ = nullptr;
    bgmClip_.samples.clear();
    for (auto& clip : sfxClips_) {
        clip.samples.clear();
    }
    pronunciationCache_.clear();
}

bool AudioManager::openStream() {
    closeStream();
    if (!initialized_) return false;

    AAudioStreamBuilder* builder = nullptr;
    if (AAudio_createStreamBuilder(&builder) != AAUDIO_OK || !builder) {
        aout << "AudioManager: AAudio_createStreamBuilder failed" << std::endl;
        return false;
    }

    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setSampleRate(builder, kSampleRate);
    AAudioStreamBuilder_setChannelCount(builder, 1);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setUsage(builder, AAUDIO_USAGE_GAME);
    AAudioStreamBuilder_setDataCallback(builder, onAudioDataCallback, this);
    AAudioStreamBuilder_setErrorCallback(builder, onAudioErrorCallback, this);

    aaudio_result_t res = AAudioStreamBuilder_openStream(builder, &stream_);
    AAudioStreamBuilder_delete(builder);

    if (res != AAUDIO_OK || !stream_) {
        aout << "AudioManager: AAudioStreamBuilder_openStream failed code=" << res << std::endl;
        stream_ = nullptr;
        return false;
    }

    if (!paused_.load(std::memory_order_relaxed)) {
        AAudioStream_requestStart(stream_);
    }
    needsReopen_.store(false, std::memory_order_relaxed);
    return true;
}

void AudioManager::closeStream() {
    if (stream_) {
        AAudioStream_requestStop(stream_);
        AAudioStream_close(stream_);
        stream_ = nullptr;
    }
}

void AudioManager::pause() {
    paused_.store(true, std::memory_order_relaxed);
    if (stream_) {
        AAudioStream_requestPause(stream_);
    }
}

void AudioManager::resume() {
    paused_.store(false, std::memory_order_relaxed);
    if (!initialized_) return;
    if (!stream_ || needsReopen_.load(std::memory_order_relaxed)) {
        openStream();
    } else {
        AAudioStream_requestStart(stream_);
    }
}

void AudioManager::update() {
    if (initialized_ && needsReopen_.exchange(false, std::memory_order_relaxed)) {
        openStream();
    }
}

void AudioManager::playClip(const AudioClip* clip, float gain) {
    if (!clip || clip->samples.empty()) return;

    std::lock_guard<std::mutex> lock(mixerMutex_);
    // Reuse inactive voice slot, or evict the oldest slot if all 8 voices are busy
    size_t targetIdx = 0;
    size_t maxCursor = 0;
    for (size_t i = 0; i < voices_.size(); ++i) {
        if (!voices_[i].active) {
            targetIdx = i;
            break;
        }
        if (voices_[i].cursor >= maxCursor) {
            maxCursor = voices_[i].cursor;
            targetIdx = i;
        }
    }
    voices_[targetIdx] = ActiveVoice{clip, 0, gain, true};
}

void AudioManager::playEffect(SoundEffect sfx) {
    if (!sfxEnabled_.load(std::memory_order_relaxed)) return;
    auto idx = static_cast<size_t>(sfx);
    if (idx < sfxClips_.size()) {
        playClip(&sfxClips_[idx], 0.78f);
    }
}

void AudioManager::playPronunciation(const char* plantKey, const char* fallbackText) {
    if (!voiceEnabled_.load(std::memory_order_relaxed)) return;

    // 1. Check for optional custom studio WAV in assets/audio/pronunciation/<key>.wav
    if (assets_ && plantKey && plantKey[0] != '\0') {
        std::string keyStr(plantKey);
        auto it = pronunciationCache_.find(keyStr);
        if (it == pronunciationCache_.end()) {
            std::vector<uint8_t> raw;
            std::string wavPath = "audio/pronunciation/" + keyStr + ".wav";
            AudioClip clip;
            if (assets_->readBinaryFile(wavPath, raw)) {
                decodeWavMono16(raw, clip);
            }
            it = pronunciationCache_.emplace(keyStr, std::move(clip)).first;
        }
        if (!it->second.samples.empty()) {
            playClip(&it->second, 0.92f);
            return;
        }
    }

    // 2. Fallback to Android built-in TextToSpeech via JNI
    if (speakCallback_ && fallbackText && fallbackText[0] != '\0') {
        speakCallback_(fallbackText);
    }
}

aaudio_data_callback_result_t AudioManager::onAudioDataCallback(
        AAudioStream* /*stream*/,
        void* userData,
        void* audioData,
        int32_t numFrames) {
    auto* self = static_cast<AudioManager*>(userData);
    return self->renderAudioFrames(static_cast<float*>(audioData), numFrames);
}

void AudioManager::onAudioErrorCallback(
        AAudioStream* /*stream*/,
        void* userData,
        aaudio_result_t error) {
    if (error == AAUDIO_ERROR_DISCONNECTED) {
        auto* self = static_cast<AudioManager*>(userData);
        self->needsReopen_.store(true, std::memory_order_relaxed);
    }
}

aaudio_data_callback_result_t AudioManager::renderAudioFrames(float* outBuffer, int32_t numFrames) {
    std::memset(outBuffer, 0, static_cast<size_t>(numFrames) * sizeof(float));

    if (paused_.load(std::memory_order_relaxed)) {
        return AAUDIO_CALLBACK_RESULT_CONTINUE;
    }

    const bool playMusic = musicEnabled_.load(std::memory_order_relaxed) && !bgmClip_.samples.empty();
    const bool playSfx = sfxEnabled_.load(std::memory_order_relaxed);

    if (playMusic) {
        constexpr float kMusicGain = 0.24f;
        const size_t bgmLen = bgmClip_.samples.size();
        for (int32_t i = 0; i < numFrames; ++i) {
            outBuffer[i] += bgmClip_.samples[bgmCursor_] * kMusicGain;
            bgmCursor_ = (bgmCursor_ + 1) % bgmLen;
        }
    }

    if (playSfx && mixerMutex_.try_lock()) {
        for (auto& v : voices_) {
            if (!v.active || !v.clip) continue;
            const auto& samples = v.clip->samples;
            const size_t total = samples.size();
            for (int32_t i = 0; i < numFrames && v.cursor < total; ++i) {
                outBuffer[i] += samples[v.cursor++] * v.gain;
            }
            if (v.cursor >= total) {
                v.active = false;
            }
        }
        mixerMutex_.unlock();
    }

    // Soft-clip safety limiter
    for (int32_t i = 0; i < numFrames; ++i) {
        outBuffer[i] = std::clamp(outBuffer[i], -0.95f, 0.95f);
    }

    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

} // namespace flora
