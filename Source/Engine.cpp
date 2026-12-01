#include "Engine.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <utility>

namespace stipple
{
namespace
{
constexpr double twoPi = 6.28318530717958647692;
constexpr double noiseLowPassCoefficient = 0.08;
constexpr double noiseLowPassPower = noiseLowPassCoefficient / (2.0 - noiseLowPassCoefficient);

double draw(std::mt19937& random) noexcept
{
    return static_cast<double>(random()) / 4294967296.0;
}

int noteKey(int channel, int note) noexcept
{
    assert(channel >= 1 && channel <= 16 && note >= 0 && note <= 127);
    return (channel - 1) * 128 + note;
}
}

NoteScheduler::NoteScheduler(std::uint32_t seed) : random(seed) {}

void NoteScheduler::prepare(double sampleRate)
{
    assert(sampleRate > 0.0);
    rate = sampleRate;
    maximumDelay = static_cast<Sample>(rate / 200.0);
    events.resize(static_cast<std::size_t>(maximumDelay + 1));
    reset();
}

void NoteScheduler::reset() noexcept
{
    std::fill(events.begin(), events.end(), VoiceEvents {});
    overflowByKey.fill(0);
    heldCount = 0;
    active = -1;
    outstandingOverflow = 0;
    overflows = 0;
    position = 0;
    triggerDue = 0;
    gateDue = 0;
    gateDelay = 0;
}

void NoteScheduler::setControls(double probabilityPercent, double jitterMs) noexcept
{
    probability = std::clamp(probabilityPercent, 0.0, 100.0);
    jitter = static_cast<Sample>(std::clamp(jitterMs, 0.0, 5.0) * rate / 1000.0);
}

NoteScheduler::Sample NoteScheduler::chooseDelay(Sample previousDue) noexcept
{
    const auto minimum = std::clamp(previousDue - position, Sample { 0 }, maximumDelay);
    const auto limit = std::max(minimum, jitter);
    return minimum + static_cast<Sample>(draw(random) * static_cast<double>(limit - minimum + 1));
}

void NoteScheduler::schedule(Slot slot, Sample due, VoiceEvent event) noexcept
{
    assert(due >= position && due - position <= maximumDelay);
    auto& pending = events[static_cast<std::size_t>(due) % events.size()].*slot;
    // At a shared output sample, the last note supplies pitch/velocity and any onset restarts the pitch envelope.
    if (pending)
        event.starts = event.starts || pending->starts;
    pending = event;
}

void NoteScheduler::noteOn(int channel, int note, int velocity) noexcept
{
    assert(velocity > 0 && velocity <= 127);
    const int key = noteKey(channel, note);
    const bool accepted = probability > 0.0 && draw(random) * 100.0 < probability;
    auto& overflow = overflowByKey[static_cast<std::size_t>(key)];

    if (heldCount == held.size() || overflow != 0)
    {
        ++overflow;
        if (outstandingOverflow++ == 0)
            ++overflows;
    }
    else
    {
        held[heldCount] = { key, accepted ? velocity : 0 };
        if (accepted)
        {
            const bool starts = active < 0;
            if (starts)
                gateDelay = chooseDelay(gateDue);
            active = static_cast<int>(heldCount);
            gateDue = position + gateDelay;
            schedule(&VoiceEvents::gate, gateDue, { note, velocity, starts });
        }
        ++heldCount;
    }

    if (accepted)
    {
        triggerDue = position + chooseDelay(triggerDue);
        schedule(&VoiceEvents::trigger, triggerDue, { note, velocity, true });
    }
}

void NoteScheduler::noteOff(int channel, int note) noexcept
{
    const int key = noteKey(channel, note);
    const auto end = held.begin() + static_cast<std::ptrdiff_t>(heldCount);
    const auto match = std::find_if(held.begin(), end, [key](const auto& heldNote) { return heldNote.key == key; });
    if (match == end)
    {
        auto& overflow = overflowByKey[static_cast<std::size_t>(key)];
        if (overflow != 0)
        {
            --overflow;
            --outstandingOverflow;
        }
        return;
    }

    const int index = static_cast<int>(match - held.begin());
    if (match->velocity > 0)
        gateDue = position + gateDelay;

    if (index == active)
    {
        active = index - 1;
        while (active >= 0 && held[static_cast<std::size_t>(active)].velocity == 0)
            --active;

        auto next = VoiceEvent { note, 0, false };
        if (active >= 0)
        {
            const auto& previous = held[static_cast<std::size_t>(active)];
            next = { previous.key % 128, previous.velocity, false };
        }
        schedule(&VoiceEvents::gate, gateDue, next);
    }
    else if (index < active)
    {
        --active;
    }

    std::move(match + 1, end, match);
    --heldCount;
}

VoiceEvents NoteScheduler::advance() noexcept
{
    return std::exchange(events[static_cast<std::size_t>(position++) % events.size()], {});
}

unsigned NoteScheduler::takeOverflows() noexcept
{
    return std::exchange(overflows, 0);
}

Engine::Engine(std::uint32_t seed) : scheduler(seed), noiseRandom(seed ^ 0x9e3779b9u) {}

void Engine::prepare(double sampleRate)
{
    rate = sampleRate;
    smoothing = -std::expm1(-1.0 / (rate * 0.002));
    scheduler.prepare(rate);
    reset();
}

void Engine::reset() noexcept
{
    scheduler.reset();
    trigger = {};
    gate = {};
    pitchDepth = 0.0;
    pitchOffset = 0.0;
    firstBlock = true;
}

void Engine::beginBlock(const Settings& settings) noexcept
{
    scheduler.setControls(settings.probability, settings.jitterMs);
    gateMode = settings.gateMode;
    pitchOffsetTarget = std::floor(settings.pitch * 100.0 + 0.5) * 0.01;
    pitchDepthTarget = settings.pitchEnvelope ? settings.pitchAmount : 0.0;
    pitchDecay = std::exp(std::log(0.01) / (rate * settings.pitchDecayMs * 0.001));

    for (std::size_t i = 0; i < settings.sources.size(); ++i)
    {
        const auto& source = settings.sources[i];
        attack[i] = source.attackMs <= 0.0 ? 1.0 : -std::expm1(-1.0 / (rate * source.attackMs * 0.001));
        decay[i] = std::exp(-1.0 / (rate * source.decayMs * 0.001));
        targets.mix[i] = source.mix;
    }
    targets.width = settings.pulseWidth;
    targets.color = settings.noiseColor;
    targets.detune = settings.detune;
    targets.output = settings.output;
    if (std::exchange(firstBlock, false))
        smoothed = targets;
}

void Engine::noteOn(int channel, int note, int velocity) noexcept
{
    scheduler.noteOn(channel, note, velocity);
}

void Engine::noteOff(int channel, int note) noexcept
{
    scheduler.noteOff(channel, note);
}

float Engine::renderSample() noexcept
{
    const auto events = scheduler.advance();
    const auto smooth = [this](double& current, double target) { current += (target - current) * smoothing; };
    smooth(pitchOffset, pitchOffsetTarget);
    smooth(pitchDepth, pitchDepthTarget);
    smooth(smoothed.width, targets.width);
    smooth(smoothed.color, targets.color);
    smooth(smoothed.detune, targets.detune);
    smooth(smoothed.output, targets.output);
    for (std::size_t i = 0; i < smoothed.mix.size(); ++i)
        smooth(smoothed.mix[i], targets.mix[i]);

    const double color = smoothed.color * 2.0 - 1.0;
    const double whiteMix = 1.0 - std::max(0.0, -color);
    const double filteredMix = -color;
    const double gain = 1.0 / std::sqrt(whiteMix * whiteMix
                                      + 2.0 * whiteMix * filteredMix * noiseLowPassCoefficient
                                      + filteredMix * filteredMix * noiseLowPassPower);
    const auto triggerSample = renderVoice(trigger, false, events.trigger, whiteMix * gain, filteredMix * gain);
    const auto gateSample = renderVoice(gate, true, events.gate, whiteMix * gain, filteredMix * gain);
    return static_cast<float>(0.2 * smoothed.output * (gateMode ? gateSample : triggerSample));
}

double Engine::renderVoice(Voice& voice, bool gated, const std::optional<VoiceEvent>& event,
                           double whiteGain, double filteredGain) noexcept
{
    const bool starts = event && event->starts;
    if (event)
    {
        voice.note = event->note;
        voice.velocity = static_cast<double>(event->velocity) / 127.0;
    }

    for (std::size_t i = 0; i < voice.envelopes.size(); ++i)
    {
        auto& envelope = voice.envelopes[i];
        envelope.target = gated || starts ? voice.velocity : envelope.target * decay[i];
        if (gated && voice.velocity == 0.0)
            envelope.value *= decay[i];
        else
            envelope.value += (envelope.target - envelope.value) * attack[i];
    }

    voice.pitchEnvelope = starts ? 1.0 : voice.pitchEnvelope * pitchDecay;
    const double semitones = static_cast<double>(voice.note - 69) + pitchOffset
                          + smoothed.detune / 100.0 + voice.pitchEnvelope * pitchDepth;
    const double frequency = std::min(440.0 * std::exp2(semitones / 12.0), rate * 0.49);
    const double sine = std::sin(twoPi * voice.phase);
    const double pulse = voice.phase < smoothed.width ? 1.0 : -1.0;
    voice.phase += frequency / rate;
    voice.phase -= std::floor(voice.phase);

    const double white = 2.0 * draw(noiseRandom) - 1.0;
    voice.noiseLowPass += (white - voice.noiseLowPass) * noiseLowPassCoefficient;
    const double noise = white * whiteGain + voice.noiseLowPass * filteredGain;

    return sine * smoothed.mix[0] * voice.envelopes[0].value
         + pulse * smoothed.mix[1] * voice.envelopes[1].value
         + noise * smoothed.mix[2] * voice.envelopes[2].value;
}

unsigned Engine::takeOverflows() noexcept
{
    return scheduler.takeOverflows();
}
}
