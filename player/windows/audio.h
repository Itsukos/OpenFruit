// Sound through the normal output of Windows (WASAPI). Follows the user when they choose another output.
#pragma once
#include <cstdint>
#include <memory>
class Audio {
public:
    Audio(); ~Audio();
    bool open();                                                                        // tries again if there was no output. Call from the thread that plays
    int waiting();                                                                      // samples not heard yet. -1: there is no sound now
    void write(const int16_t *samples, int count, float volume);                        // SOUND_RATE, one channel
private:
    struct Parts; std::unique_ptr<Parts> p;
};
