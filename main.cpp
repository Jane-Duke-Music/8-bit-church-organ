// main.cpp
// Proletarian Orchestra - Clean Working Version (Polyphonic Square)

#include <iostream>
#include <atomic>
#include <cmath>
#include <portaudio.h>
#include <RtMidi.h>

const float SAMPLE_RATE = 48000.0f;
const int FRAMES_PER_BUFFER = 512;
const int MAX_VOICES = 16;

struct Voice {
    std::atomic<float> frequency{0.0f};
    std::atomic<bool> active{false};
    float phase = 0.0f;
};

struct SynthState {
    Voice voices[MAX_VOICES];
};

static int audioCallback(const void*, void* output, unsigned long frames,
                         const PaStreamCallbackTimeInfo*, PaStreamCallbackFlags, void* userData) {
    
    float* out = (float*)output;
    SynthState* state = (SynthState*)userData;

    for (unsigned long i = 0; i < frames; ++i) {
        float sample = 0.0f;
        for (int v = 0; v < MAX_VOICES; ++v) {
            Voice& voice = state->voices[v];
            if (!voice.active.load()) continue;

            voice.phase += voice.frequency.load() / SAMPLE_RATE;
            if (voice.phase >= 1.0f) voice.phase -= 1.0f;

            float wave = (voice.phase < 0.5f) ? 1.0f : -1.0f;
            sample += wave * 0.2f;
        }
        *out++ = sample;
    }
    return paContinue;
}

void midiCallback(double, std::vector<unsigned char>* message, void* userData) {
    SynthState* state = (SynthState*)userData;
    if (message->size() < 3) return;

    unsigned char status = message->at(0) & 0xF0;
    unsigned char note = message->at(1);
    unsigned char velocity = message->at(2);

    if (status == 0x90 && velocity > 0) {
        float freq = 440.0f * std::pow(2.0f, (note - 69.0f) / 12.0f);
        for (int i = 0; i < MAX_VOICES; ++i) {
            if (!state->voices[i].active.load()) {
                state->voices[i].frequency.store(freq);
                state->voices[i].active.store(true);
                return;
            }
        }
        // Steal
        state->voices[0].frequency.store(freq);
        state->voices[0].active.store(true);
    } else if (status == 0x80 || (status == 0x90 && velocity == 0)) {
        float target = 440.0f * std::pow(2.0f, (note - 69.0f) / 12.0f);
        for (int i = 0; i < MAX_VOICES; ++i) {
            if (std::abs(state->voices[i].frequency.load() - target) < 2.0f) {
                state->voices[i].active.store(false);
            }
        }
    }
}

int main() {
    std::cout << "Proletarian Orchestra - Clean Square Polyphonic Version\n" << std::endl;

    SynthState state;

    Pa_Initialize();
    PaStreamParameters outputParams{};
    outputParams.device = Pa_GetDefaultOutputDevice();
    outputParams.channelCount = 1;
    outputParams.sampleFormat = paFloat32;
    outputParams.suggestedLatency = Pa_GetDeviceInfo(outputParams.device)->defaultLowOutputLatency;
    outputParams.hostApiSpecificStreamInfo = nullptr;

    PaStream* stream = nullptr;
    Pa_OpenStream(&stream, nullptr, &outputParams, SAMPLE_RATE, FRAMES_PER_BUFFER, paNoFlag, audioCallback, &state);
    Pa_StartStream(stream);

    RtMidiIn* midiIn = new RtMidiIn();
    unsigned int portCount = midiIn->getPortCount();
    for (unsigned int i = 0; i < portCount; ++i) {
        std::cout << i << ": " << midiIn->getPortName(i) << std::endl;
    }

    if (portCount > 0) {
        midiIn->openPort(1);   // Change to your V25 port if needed
        midiIn->setCallback(midiCallback, &state);
        std::cout << "MIDI ready - Play your V25!" << std::endl;
    }

    std::cout << "Press Enter to quit..." << std::endl;
    std::cin.get();

    Pa_StopStream(stream);
    Pa_CloseStream(stream);
    Pa_Terminate();
    delete midiIn;

    return 0;
}