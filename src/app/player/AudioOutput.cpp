#include "app/player/AudioOutput.h"
#include "app/player/MediaSession.h"

#include <miniaudio.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <mutex>

namespace AudioOutput {

    namespace {
        constexpr float FADE_SECONDS = 0.015f;

        ma_device device;
        bool ready = false;
        std::mutex sourceLock;
        std::shared_ptr<MediaSession> source;
        std::atomic<float> volume{1.0f};
        float gain = 0.0f;

        void render(ma_device* target, void* output, const void*, ma_uint32 frameCount) {
            float* samples = (float*) output;
            std::memset(samples, 0, (size_t) frameCount * 2 * sizeof(float));
            std::lock_guard<std::mutex> guard(sourceLock);
            MediaSession* session = source.get();
            float wanted = session != nullptr && !session->paused() ? 1.0f : 0.0f;
            if (session != nullptr && (wanted > 0.0f || gain > 0.0001f)) {
                session->pull(samples, (int) frameCount);
            }
            float step = 1.0f / (FADE_SECONDS * (float) target->sampleRate);
            float level = volume.load();
            for (ma_uint32 i = 0; i < frameCount; i++) {
                gain += std::clamp(wanted - gain, -step, step);
                float scale = gain * level;
                samples[i * 2] *= scale;
                samples[i * 2 + 1] *= scale;
            }
        }
    }

    bool open() {
        if (ready) {
            return true;
        }
        ma_device_config config = ma_device_config_init(ma_device_type_playback);
        config.playback.format = ma_format_f32;
        config.playback.channels = 2;
        config.sampleRate = 0;
        config.dataCallback = render;
        if (ma_device_init(nullptr, &config, &device) != MA_SUCCESS) {
            return false;
        }
        if (ma_device_start(&device) != MA_SUCCESS) {
            ma_device_uninit(&device);
            return false;
        }
        ready = true;
        return true;
    }

    void close() {
        if (!ready) {
            return;
        }
        ma_device_uninit(&device);
        ready = false;
        std::lock_guard<std::mutex> guard(sourceLock);
        source.reset();
    }

    int sampleRate() {
        return ready ? (int) device.sampleRate : 0;
    }

    void attach(std::shared_ptr<MediaSession> session) {
        std::shared_ptr<MediaSession> previous;
        {
            std::lock_guard<std::mutex> guard(sourceLock);
            if (source == session) {
                return;
            }
            previous = std::move(source);
            source = std::move(session);
            gain = 0.0f;
        }
    }

    void detach(const MediaSession* session) {
        std::shared_ptr<MediaSession> previous;
        {
            std::lock_guard<std::mutex> guard(sourceLock);
            if (source.get() != session) {
                return;
            }
            previous = std::move(source);
            gain = 0.0f;
        }
    }

    void setVolume(float value) {
        volume = std::clamp(value, 0.0f, 1.0f);
    }
}
