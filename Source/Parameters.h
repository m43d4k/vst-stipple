#pragma once

#include "Engine.h"

namespace stipple
{
enum class Parameter
{
    mode, sineMix, sineAttack, sineDecay, pulseMix, pulseAttack, pulseDecay, pulseWidth,
    noiseMix, noiseAttack, noiseDecay, noiseColor, pitch, detune, pitchEnvelope, pitchAmount,
    pitchDecay, probability, jitter, output, count
};

struct ParameterInfo
{
    const char* id;
    const char* name;
    float minimum;
    float maximum;
    float initial;
    const char* unit = "";
    int decimals = 2;
    float interval = 0.0f;
};

inline constexpr auto parameterCount = static_cast<std::size_t>(Parameter::count);
inline constexpr Settings defaults {};
inline constexpr std::array<ParameterInfo, parameterCount> parameterInfo {{
    { "mode", "Mode", 0, 1, 0 },
    { "sineMix", "Sine Mix", 0, 1, static_cast<float>(defaults.sources[0].mix) },
    { "sineAttack", "Sine Attack", 0, 20, static_cast<float>(defaults.sources[0].attackMs), "ms" },
    { "sineDecay", "Sine Decay", 1, 500, static_cast<float>(defaults.sources[0].decayMs), "ms" },
    { "pulseMix", "Pulse Mix", 0, 1, static_cast<float>(defaults.sources[1].mix) },
    { "pulseAttack", "Pulse Attack", 0, 20, static_cast<float>(defaults.sources[1].attackMs), "ms" },
    { "pulseDecay", "Pulse Decay", 1, 500, static_cast<float>(defaults.sources[1].decayMs), "ms" },
    { "pulseWidth", "Pulse Width", 0.02f, 0.98f, static_cast<float>(defaults.pulseWidth) },
    { "noiseMix", "Noise Mix", 0, 1, static_cast<float>(defaults.sources[2].mix) },
    { "noiseAttack", "Noise Attack", 0, 20, static_cast<float>(defaults.sources[2].attackMs), "ms" },
    { "noiseDecay", "Noise Decay", 1, 500, static_cast<float>(defaults.sources[2].decayMs), "ms" },
    { "noiseColor", "Noise Color", 0, 1, static_cast<float>(defaults.noiseColor) },
    { "pitch", "Pitch", -24, 24, static_cast<float>(defaults.pitch), "st", 2, 0.01f },
    { "detune", "Detune", -50, 50, static_cast<float>(defaults.detune), "cents", 1 },
    { "pitchEnv", "Pitch Env", 0, 1, 0 },
    { "pitchAmount", "Pitch Amount", -48, 48, static_cast<float>(defaults.pitchAmount), "st" },
    { "pitchDecay", "Pitch Decay", 0.1f, 500, static_cast<float>(defaults.pitchDecayMs), "ms" },
    { "probability", "Probability", 0, 100, static_cast<float>(defaults.probability), "%", 1 },
    { "jitter", "Jitter", 0, 5, static_cast<float>(defaults.jitterMs), "ms" },
    { "output", "Output", 0, 1, static_cast<float>(defaults.output) },
}};

inline constexpr auto indexOf(Parameter parameter) noexcept
{
    return static_cast<std::size_t>(parameter);
}

inline constexpr const ParameterInfo& describe(Parameter parameter) noexcept
{
    return parameterInfo[indexOf(parameter)];
}
}
