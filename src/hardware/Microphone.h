#ifndef MICROPHONE_H
#define MICROPHONE_H

#include <atomic>

class Microphone {
public:
    // Initializes the ES8311 codec + I2S RX and starts the sampler task.
    bool begin();

    // Smoothed RMS amplitude of the microphone signal (raw 16-bit sample units).
    static int rms();
    // Peak absolute sample seen in the last analysis window.
    static int peak();
    static bool available();

private:
    static void samplerTask(void *param);
    static std::atomic<int> s_rms;
    static std::atomic<int> s_peak;
    static std::atomic<bool> s_available;
};

#endif // MICROPHONE_H
