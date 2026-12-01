#include "PluginEditor.h"

namespace stipple
{
namespace
{
const juce::Colour background(0xff16191b);
const juce::Colour panelColor(0xff202427);
const juce::Colour border(0xff393f42);
const juce::Colour textColor(0xffeef1ed);
const juce::Colour secondary(0xffb6c0bb);
const juce::Colour accent(0xffc4e783);
const juce::Colour warning(0xfff2b77f);

enum PanelIndex { midiPanel, soundPanel, pitchPanel, errorPanel, outPanel };
constexpr std::array<const char*, 5> panelLabels { "MIDI", "SOUND", "PITCH", "ERROR", "OUT" };

void configureLabel(juce::Label& label, const juce::String& text, juce::Justification position)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::FontOptions(13.0f));
    label.setJustificationType(position);
    label.setColour(juce::Label::textColourId, secondary);
}

juce::Rectangle<int> panelContents(juce::Rectangle<int> area)
{
    area.reduce(12, 8);
    area.removeFromTop(22);
    return area;
}
}

PluginEditor::PluginEditor(PluginProcessor& processorToEdit)
    : AudioProcessorEditor(processorToEdit), owner(processorToEdit)
{
    theme.setColour(juce::Slider::rotarySliderFillColourId, accent);
    theme.setColour(juce::Slider::rotarySliderOutlineColourId, border);
    theme.setColour(juce::Slider::thumbColourId, textColor);
    theme.setColour(juce::Slider::textBoxTextColourId, textColor);
    theme.setColour(juce::Slider::textBoxBackgroundColourId, background);
    theme.setColour(juce::Slider::textBoxOutlineColourId, border);
    theme.setColour(juce::ComboBox::backgroundColourId, background);
    theme.setColour(juce::ComboBox::outlineColourId, border);
    theme.setColour(juce::ComboBox::textColourId, textColor);
    setLookAndFeel(&theme);

    addChoice(Parameter::mode, mode, modeCaption, { "Trigger", "Gate" });
    addChoice(Parameter::pitchEnvelope, pitchEnvelope, envelopeCaption, { "Off", "On" });
    modeAttachment = std::make_unique<Attachment::ComboBoxAttachment>(owner.state, describe(Parameter::mode).id, mode);
    envelopeAttachment = std::make_unique<Attachment::ComboBoxAttachment>(owner.state, describe(Parameter::pitchEnvelope).id, pitchEnvelope);

    addKnob(Parameter::sineMix, "Mix");
    addKnob(Parameter::sineAttack, "Attack");
    addKnob(Parameter::sineDecay, "Decay");
    addKnob(Parameter::pulseMix, "Mix");
    addKnob(Parameter::pulseAttack, "Attack");
    addKnob(Parameter::pulseDecay, "Decay");
    addKnob(Parameter::pulseWidth, "Width");
    addKnob(Parameter::noiseMix, "Mix");
    addKnob(Parameter::noiseAttack, "Attack");
    addKnob(Parameter::noiseDecay, "Decay");
    addKnob(Parameter::noiseColor, "Color");
    addKnob(Parameter::pitch, "Pitch");
    addKnob(Parameter::detune, "Detune");
    addKnob(Parameter::pitchAmount, "Amount");
    addKnob(Parameter::pitchDecay, "Decay");
    addKnob(Parameter::probability, "Probability");
    addKnob(Parameter::jitter, "Jitter");
    addKnob(Parameter::output, "Level");

    configureLabel(overflowNotice, {}, juce::Justification::centredLeft);
    overflowNotice.setFont(juce::FontOptions(11.0f));
    overflowNotice.setColour(juce::Label::textColourId, warning);
    addAndMakeVisible(overflowNotice);
    setSize(820, 520);
    timerCallback();
    startTimerHz(20);
}

PluginEditor::~PluginEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void PluginEditor::addChoice(Parameter parameter, juce::ComboBox& choice, juce::Label& caption,
                             std::initializer_list<const char*> items)
{
    choice.setName(describe(parameter).name);
    int id = 1;
    for (const auto* item : items)
        choice.addItem(item, id++);
    configureLabel(caption, describe(parameter).name, juce::Justification::centredLeft);
    addAndMakeVisible(caption);
    addAndMakeVisible(choice);
}

void PluginEditor::addKnob(Parameter parameter, const char* caption)
{
    auto knob = std::make_unique<Knob>();
    const auto& info = describe(parameter);
    knob->slider.setName(info.name);
    knob->slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    knob->slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 19);
    knob->slider.setTextValueSuffix(*info.unit == '\0' ? juce::String() : juce::String(" ") + info.unit);
    configureLabel(knob->caption, caption, juce::Justification::centred);
    knob->attachment = std::make_unique<Attachment::SliderAttachment>(owner.state, info.id, knob->slider);
    addAndMakeVisible(knob->caption);
    addAndMakeVisible(knob->slider);
    knobs[indexOf(parameter)] = std::move(knob);
}

void PluginEditor::placeKnob(Parameter parameter, Bounds bounds)
{
    auto& knob = *knobs[indexOf(parameter)];
    knob.caption.setBounds(bounds.removeFromTop(17));
    knob.slider.setBounds(bounds.withSizeKeepingCentre(76, bounds.getHeight()));
}

void PluginEditor::placeRow(Bounds bounds, std::initializer_list<Parameter> parameters)
{
    const auto width = bounds.getWidth() / static_cast<int>(parameters.size());
    for (auto parameter : parameters)
        placeKnob(parameter, bounds.removeFromLeft(width));
}

void PluginEditor::resized()
{
    auto area = getLocalBounds().reduced(14);
    auto left = area.removeFromLeft(186);
    area.removeFromLeft(12);

    panels[midiPanel] = left.removeFromTop(118);
    left.removeFromTop(12);
    panels[errorPanel] = left.removeFromTop(142);
    left.removeFromTop(12);
    panels[outPanel] = left.removeFromTop(142);

    panels[soundPanel] = area.removeFromTop(350);
    area.removeFromTop(12);
    panels[pitchPanel] = area;

    auto midiArea = panelContents(panels[midiPanel]);
    modeCaption.setBounds(midiArea.removeFromTop(18));
    mode.setBounds(midiArea.removeFromTop(26));
    midiArea.removeFromTop(4);
    overflowNotice.setBounds(midiArea.removeFromTop(18));
    placeRow(panelContents(panels[errorPanel]), { Parameter::probability, Parameter::jitter });
    placeRow(panelContents(panels[outPanel]), { Parameter::output });

    auto sound = panelContents(panels[soundPanel]);
    sound.removeFromLeft(62);
    const auto rowHeight = sound.getHeight() / 3;
    const auto sineRow = sound.removeFromTop(rowHeight).reduced(0, 2);
    placeRow(sineRow.withTrimmedRight(sineRow.getWidth() / 4), { Parameter::sineMix, Parameter::sineAttack, Parameter::sineDecay });
    placeRow(sound.removeFromTop(rowHeight).reduced(0, 2), { Parameter::pulseMix, Parameter::pulseAttack, Parameter::pulseDecay, Parameter::pulseWidth });
    placeRow(sound.reduced(0, 2), { Parameter::noiseMix, Parameter::noiseAttack, Parameter::noiseDecay, Parameter::noiseColor });

    auto pitch = panelContents(panels[pitchPanel]);
    const auto column = pitch.getWidth() / 5;
    placeKnob(Parameter::pitch, pitch.removeFromLeft(column));
    placeKnob(Parameter::detune, pitch.removeFromLeft(column));
    auto choice = pitch.removeFromLeft(column).withSizeKeepingCentre(84, 54);
    envelopeCaption.setBounds(choice.removeFromTop(20));
    pitchEnvelope.setBounds(choice.removeFromTop(26));
    placeRow(pitch, { Parameter::pitchAmount, Parameter::pitchDecay });
}

void PluginEditor::paint(juce::Graphics& graphics)
{
    graphics.fillAll(background);
    for (std::size_t i = 0; i < panels.size(); ++i)
    {
        graphics.setColour(panelColor);
        graphics.fillRoundedRectangle(panels[i].toFloat(), 6.0f);
        graphics.setColour(border);
        graphics.drawRoundedRectangle(panels[i].toFloat().reduced(0.5f), 6.0f, 1.0f);
        graphics.setColour(accent);
        graphics.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        graphics.drawText(panelLabels[i], panels[i].reduced(12, 8).removeFromTop(18), juce::Justification::centredLeft);
    }

    auto rows = panelContents(panels[soundPanel]);
    const auto rowHeight = rows.getHeight() / 3;
    graphics.setColour(textColor);
    graphics.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    for (const auto* source : { "Sine", "Pulse", "Noise" })
        graphics.drawText(source, rows.removeFromTop(rowHeight).removeFromLeft(62), juce::Justification::centredLeft);
}

void PluginEditor::timerCallback()
{
    const bool gate = owner.isGateMode();
    if (gate != displayingGate)
    {
        displayingGate = gate;
        for (const auto parameter : { Parameter::sineDecay, Parameter::pulseDecay, Parameter::noiseDecay })
        {
            auto& knob = *knobs[indexOf(parameter)];
            knob.caption.setText(gate ? "Release" : "Decay", juce::dontSendNotification);
            knob.slider.setName(gate ? juce::String(describe(parameter).name).replace("Decay", "Release") : describe(parameter).name);
        }
    }
    const auto count = owner.getGateOverflowCount();
    overflowNotice.setText(count > 0 ? "Gate capacity exceeded" : "", juce::dontSendNotification);
}
}
