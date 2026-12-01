#pragma once

#include "PluginProcessor.h"

namespace stipple
{
class PluginEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PluginEditor(PluginProcessor& owner);
    ~PluginEditor() override;

    void paint(juce::Graphics& graphics) override;
    void resized() override;

private:
    using Attachment = juce::AudioProcessorValueTreeState;
    using Bounds = juce::Rectangle<int>;

    struct Knob
    {
        juce::Slider slider;
        juce::Label caption;
        std::unique_ptr<Attachment::SliderAttachment> attachment;
    };

    void addKnob(Parameter parameter, const char* caption);
    void placeKnob(Parameter parameter, Bounds bounds);
    void placeRow(Bounds bounds, std::initializer_list<Parameter> parameters);
    void addChoice(Parameter parameter, juce::ComboBox& choice, juce::Label& caption,
                   std::initializer_list<const char*> items);
    void timerCallback() override;

    juce::LookAndFeel_V4 theme;
    PluginProcessor& owner;
    std::array<Bounds, 5> panels;
    std::array<std::unique_ptr<Knob>, parameterCount> knobs;
    juce::ComboBox mode;
    juce::ComboBox pitchEnvelope;
    juce::Label modeCaption;
    juce::Label envelopeCaption;
    juce::Label overflowNotice;
    std::unique_ptr<Attachment::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<Attachment::ComboBoxAttachment> envelopeAttachment;
    bool displayingGate = false;
};
}
