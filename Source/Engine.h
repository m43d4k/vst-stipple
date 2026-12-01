#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

namespace stipple
{
struct SourceSettings
{
    double mix;
    double attackMs = 0.5;
    double decayMs = 18.0;
};

struct Settings
{
    std::array<SourceSettings, 3> sources { SourceSettings { 0.85 }, { 0.20 }, { 0.12 } };
    bool gateMode = false;
    bool pitchEnvelope = false;
    double pulseWidth = 0.25;
    double noiseColor = 0.75;
    double pitch = 0.0;
    double detune = 0.0;
    double pitchAmount = 24.0;
    double pitchDecayMs = 10.0;
    double probability = 100.0;
    double jitterMs = 0.0;
    double output = 0.80;
};

struct VoiceEvent
{
    int note;
    int velocity;
    bool starts;
};

struct VoiceEvents
{
    std::optional<VoiceEvent> trigger;
    std::optional<VoiceEvent> gate;
};

class NoteScheduler
{
public:
    explicit NoteScheduler(std::uint32_t seed);

    void prepare(double sampleRate);
    void reset() noexcept;
    void setControls(double probability, double jitterMs) noexcept;
    void noteOn(int channel, int note, int velocity) noexcept;
    void noteOff(int channel, int note) noexcept;
    VoiceEvents advance() noexcept;
    unsigned takeOverflows() noexcept;

private:
    struct HeldNote
    {
        int key;
        int velocity;
    };

    using Sample = std::int64_t;
    using Slot = std::optional<VoiceEvent> VoiceEvents::*;

    Sample chooseDelay(Sample previousDue) noexcept;
    void schedule(Slot slot, Sample due, VoiceEvent event) noexcept;

    std::mt19937 random;
    std::vector<VoiceEvents> events;
    std::array<HeldNote, 128> held {};
    std::array<std::uint64_t, 16 * 128> overflowByKey {};
    std::size_t heldCount = 0;
    int active = -1;
    std::uint64_t outstandingOverflow = 0;
    unsigned overflows = 0;
    double rate = 0.0;
    double probability = 100.0;
    Sample maximumDelay = 0;
    Sample jitter = 0;
    Sample position = 0;
    Sample triggerDue = 0;
    Sample gateDue = 0;
    Sample gateDelay = 0;
};

class Engine
{
public:
    explicit Engine(std::uint32_t seed);

    void prepare(double sampleRate);
    void reset() noexcept;
    void beginBlock(const Settings& settings) noexcept;
    void noteOn(int channel, int note, int velocity) noexcept;
    void noteOff(int channel, int note) noexcept;
    float renderSample() noexcept;
    unsigned takeOverflows() noexcept;

private:
    struct Envelope
    {
        double value = 0.0;
        double target = 0.0;
    };

    struct Voice
    {
        int note = 60;
        double velocity = 0.0;
        double phase = 0.0;
        double pitchEnvelope = 0.0;
        double noiseLowPass = 0.0;
        std::array<Envelope, 3> envelopes {};
    };

    struct ToneControls
    {
        std::array<double, 3> mix {};
        double width = 0.0;
        double color = 0.0;
        double detune = 0.0;
        double output = 0.0;
    };

    double renderVoice(Voice& voice, bool gated, const std::optional<VoiceEvent>& event,
                       double whiteGain, double filteredGain) noexcept;

    NoteScheduler scheduler;
    std::mt19937 noiseRandom;
    Voice trigger;
    Voice gate;
    ToneControls targets;
    ToneControls smoothed;
    std::array<double, 3> attack {};
    std::array<double, 3> decay {};
    double rate = 0.0;
    double smoothing = 0.0;
    double pitchDecay = 0.0;
    double pitchDepth = 0.0;
    double pitchOffset = 0.0;
    double pitchDepthTarget = 0.0;
    double pitchOffsetTarget = 0.0;
    bool gateMode = false;
    bool firstBlock = true;
};
}
