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

    struct EditorLookAndFeel final : juce::LookAndFeel_V4
    {
        void drawRotarySlider(juce::Graphics& graphics, int x, int y, int width, int height,
                              float position, float startAngle, float endAngle, juce::Slider& slider) override;
        void drawToggleButton(juce::Graphics& graphics, juce::ToggleButton& button,
                              bool highlighted, bool pressed) override;
    };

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

    EditorLookAndFeel theme;
    PluginProcessor& owner;
    std::array<Bounds, 5> panels;
    Bounds footerLogoBounds;
    Bounds soundLabelBounds;
    std::unique_ptr<juce::Drawable> footerLogo;
    std::array<std::unique_ptr<Knob>, parameterCount> knobs;
    juce::ComboBox mode;
    juce::ToggleButton pitchEnvelope;
    juce::Label modeCaption;
    juce::Label envelopeCaption;
    juce::Label overflowNotice;
    std::unique_ptr<Attachment::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<Attachment::ButtonAttachment> envelopeAttachment;
    bool displayingGate = false;
};
}
