#pragma once

#include <memory>

class MediaSession;

namespace AudioOutput {

    bool open();
    void close();
    int sampleRate();
    void attach(std::shared_ptr<MediaSession> session);
    void detach(const MediaSession* session);
    void setVolume(float volume);
}
